#include "health-resources.h"
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QStorageInfo>
#include <QLibrary>
#include <QMutexLocker>
#include <algorithm>
#include <array>
#ifdef Q_OS_WIN
#include <windows.h>
#endif
namespace augment {
namespace {
class ResourceProbe {
    uint64_t previousTotal=0,previousIdle=0;
    bool baseline=false;
    QLibrary nvml;
    using Device=void*;
    struct Utilization{unsigned gpu,memory;};
    // nvmlMemory_t v1 ABI, unsigned long long on every supported platform.
    struct Memory{unsigned long long total,free,used;};
    using Init=int(*)();
    using Count=int(*)(unsigned*);
    using Handle=int(*)(unsigned,Device*);
    using Util=int(*)(Device,Utilization*);
    using MemoryQuery=int(*)(Device,Memory*);
    Init shutdown=nullptr;
    Util utilization=nullptr;
    MemoryQuery memory=nullptr;
    std::array<Device,32> devices{};
    unsigned deviceCount=0;
public:
    ResourceProbe(){
#ifdef Q_OS_WIN
        nvml.setFileName("nvml");
#elif defined(Q_OS_LINUX)
        nvml.setFileNameAndVersion("nvidia-ml",1);
#else
        return;
#endif
        auto init=reinterpret_cast<Init>(nvml.resolve("nvmlInit_v2"));
        auto count=reinterpret_cast<Count>(nvml.resolve("nvmlDeviceGetCount_v2"));
        auto handle=reinterpret_cast<Handle>(nvml.resolve("nvmlDeviceGetHandleByIndex_v2"));
        auto query=reinterpret_cast<Util>(nvml.resolve("nvmlDeviceGetUtilizationRates"));
        auto memoryQuery=reinterpret_cast<MemoryQuery>(nvml.resolve("nvmlDeviceGetMemoryInfo"));
        auto close=reinterpret_cast<Init>(nvml.resolve("nvmlShutdown"));
        if(!init||!count||!handle||(!query&&!memoryQuery)||!close||init()!=0)return;
        shutdown=close;utilization=query;memory=memoryQuery;
        unsigned n=0;if(count(&n)!=0)return;
        for(unsigned i=0;i<qMin(n,unsigned(devices.size()));++i){
            Device dev=nullptr;if(handle(i,&dev)==0&&dev)devices[deviceCount++]=dev;
        }
    }
    ~ResourceProbe(){if(shutdown)shutdown();}
    std::optional<double> cpu(){
        uint64_t total=0,idle=0;
#ifdef Q_OS_LINUX
        QFile file("/proc/stat");if(!file.open(QIODevice::ReadOnly))return {};
        const auto fields=file.readLine(512).simplified().split(' ');
        if(fields.size()<9||fields.first()!="cpu")return {};
        for(int i=1;i<=8;++i){bool ok=false;auto v=fields[i].toULongLong(&ok);if(!ok)return {};total+=v;if(i==4||i==5)idle+=v;}
#elif defined(Q_OS_WIN)
        FILETIME i,k,u;if(!GetSystemTimes(&i,&k,&u))return {};
        auto value=[](FILETIME t){return (uint64_t(t.dwHighDateTime)<<32)|t.dwLowDateTime;};
        idle=value(i);total=value(k)+value(u);
#else
        return {};
#endif
        std::optional<double> result;
        if(baseline&&total>previousTotal&&idle>=previousIdle&&idle-previousIdle<=total-previousTotal)
            result=100.*(1.-double(idle-previousIdle)/double(total-previousTotal));
        previousTotal=total;previousIdle=idle;baseline=true;return result;
    }
    ResourceSample sample(const QString &recordingDirectory){
        ResourceSample result;result.cpu=cpu();
        // Do not fall back to the OS disk for an absent or invalid path.
        // QStorageInfo may block on the filesystem; keep it on this worker.
        if(!recordingDirectory.isEmpty()&&QFileInfo(recordingDirectory).isAbsolute()&&QFileInfo(recordingDirectory).isDir()){
            const QStorageInfo storage(recordingDirectory);
            if(storage.isValid()&&storage.isReady()&&storage.bytesAvailable()>=0)
                result.recordingFreeBytes=uint64_t(storage.bytesAvailable());
        }
        auto add=[&](double load,const QString &label){
            if(load<0||load>100)return;
            if(!result.gpu||load>*result.gpu){result.gpu=load;result.gpuLabel=label;}
        };
        auto addMemory=[&](uint64_t used,uint64_t total,const QString &label){
            GpuMemorySample candidate{used,total,label};
            if(!candidate.valid())return;
            if(!result.gpuMemory||candidate.percent()>result.gpuMemory->percent())
                result.gpuMemory=candidate;
        };
        for(unsigned i=0;i<deviceCount;++i){
            const auto label=QString("NVIDIA %1").arg(i+1);
            Utilization data{};
            if(utilization&&utilization(devices[i],&data)==0)add(data.gpu,label);
            Memory bytes{};
            if(memory&&memory(devices[i],&bytes)==0)addMemory(bytes.used,bytes.total,label);
        }
#ifdef Q_OS_LINUX
        const QDir drm("/sys/class/drm");
        for(const auto &name:drm.entryList({"card*"},QDir::Dirs|QDir::NoDotAndDotDot)){
            QFile f(drm.filePath(name+"/device/gpu_busy_percent"));
            if(f.open(QIODevice::ReadOnly)){
                bool ok=false;const int load=f.read(32).trimmed().toInt(&ok);if(ok)add(load,name);
            }
            // Only dedicated VRAM, never GTT/shared system memory.
            auto readBytes=[&](const QString &field)->std::optional<uint64_t>{
                QFile file(drm.filePath(name+"/device/"+field));
                if(!file.open(QIODevice::ReadOnly))return {};
                bool ok=false;const auto value=file.read(64).trimmed().toULongLong(&ok);
                return ok?std::optional<uint64_t>(value):std::nullopt;
            };
            const auto used=readBytes("mem_info_vram_used"),total=readBytes("mem_info_vram_total");
            if(used&&total)addMemory(*used,*total,name);
        }
#endif
        return result;
    }
};
}
void HealthResources::stop(){
    {QMutexLocker lock(&mutex_);stopping_=true;wake_.wakeAll();}
    wait();
}
ResourceSample HealthResources::latest(const QString &recordingDirectory){
    QMutexLocker lock(&mutex_);
    if(recordingDirectory_!=recordingDirectory){recordingDirectory_=recordingDirectory;wake_.wakeAll();}
    if(std::chrono::steady_clock::now()-sampled_>std::chrono::seconds(6))return {};
    auto result=latest_;
    // A profile/path switch must not report the previous filesystem's space.
    if(sampledDirectory_!=recordingDirectory_)result.recordingFreeBytes.reset();
    return result;
}
void HealthResources::run(){
    ResourceProbe probe;
    for(;;){
        QString directory;
        {QMutexLocker lock(&mutex_);if(stopping_)break;directory=recordingDirectory_;}
        auto sample=probe.sample(directory);
        QMutexLocker lock(&mutex_);
        if(stopping_)break;
        latest_=std::move(sample);sampledDirectory_=directory;sampled_=std::chrono::steady_clock::now();
        wake_.wait(&mutex_,2000);
        if(stopping_)break;
    }
}
}
