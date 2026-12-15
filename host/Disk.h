#pragma once
#include <winioctl.h>
#include <pdh.h>
#include <pdhmsg.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <atomic>

// The rates and free space belong to the Windows volume. Never associate
// temperature from disk 0 with a volume on a different or spanned drive.
struct DiskMeter {
    wchar_t root[4]{};
    PDH_HQUERY query{};
    PDH_HCOUNTER counters[4]{};
    ULONGLONG retry{},nextTemp{},nextSpace{};
    float busy=-1,read=-1,write=-1,latency=-1;
    int celsius=-1;
    bool solid=false;
    // A slow controller must not stall painting, the tray or keyboard feedback.
    PTP_WORK work{};
    struct Reading {int celsius=-1;bool solid=false;};
    Reading pending{};
    std::atomic<bool> done{false};
    bool running=false,requestedTemp=false;
    ULONGLONG freeBytes{},totalBytes{};
    DiskMeter(){
        wchar_t path[MAX_PATH]{};
        auto n=GetWindowsDirectoryW(path,MAX_PATH);
        if(n>=3 && n<MAX_PATH && path[1]==L':')wcsncpy_s(root,path,3);
    }
    ~DiskMeter(){
        if(work){WaitForThreadpoolWorkCallbacks(work,TRUE);CloseThreadpoolWork(work);}
        close();
    }
    DiskMeter(const DiskMeter&)=delete;
    void close(){
        if(query)PdhCloseQuery(query);
        query=nullptr;
        busy=read=write=latency=-1;
    }
    bool open(){
        if(!root[0] || PdhOpenQueryW(nullptr,0,&query))return false;
        constexpr const wchar_t* names[]={L"% Idle Time",L"Disk Read Bytes/sec",L"Disk Write Bytes/sec",L"Avg. Disk sec/Transfer"};
        for(int i=0;i<4;i++){
            wchar_t path[128];
            swprintf_s(path,L"\\LogicalDisk(%c:)\\%s",root[0],names[i]);
            if(PdhAddEnglishCounterW(query,path,0,&counters[i])){
                counters[i]=nullptr;
                if(i==0)return false;
            }
        }
        return true;
    }
    float value(int i)const{
        PDH_FMT_COUNTERVALUE v{};
        if(!counters[i] || PdhGetFormattedCounterValue(counters[i],PDH_FMT_DOUBLE|PDH_FMT_NOCAP100,nullptr,&v) ||
           v.CStatus>PDH_CSTATUS_NEW_DATA || !std::isfinite(v.doubleValue) || v.doubleValue<0)return -1;
        return float(v.doubleValue);
    }
    struct Device {
        HANDLE h;
        explicit Device(const wchar_t* name):h(CreateFileW(name,0,FILE_SHARE_READ|FILE_SHARE_WRITE,nullptr,OPEN_EXISTING,0,nullptr)){}
        ~Device(){if(h!=INVALID_HANDLE_VALUE)CloseHandle(h);}
        Device(const Device&)=delete;
        DWORD property(STORAGE_PROPERTY_ID id,void* buffer,DWORD size) const{
            STORAGE_PROPERTY_QUERY q{};q.PropertyId=id;q.QueryType=PropertyStandardQuery;
            DWORD bytes=0;
            return DeviceIoControl(h,IOCTL_STORAGE_QUERY_PROPERTY,&q,sizeof(q),buffer,size,&bytes,nullptr)?bytes:0;
        }
    };
    static void CALLBACK measure(PTP_CALLBACK_INSTANCE,void* ctx,PTP_WORK){
        auto self=static_cast<DiskMeter*>(ctx);
        self->pending={};
        self->sensor(self->pending);
        self->done.store(true);
    }
    void sensor(Reading& out) const{
        wchar_t path[64];
        swprintf_s(path,L"\\\\.\\%c:",root[0]);
        Device volume(path);
        VOLUME_DISK_EXTENTS ext{};
        DWORD bytes=0;
        if(!DeviceIoControl(volume.h,IOCTL_VOLUME_GET_VOLUME_DISK_EXTENTS,nullptr,0,&ext,sizeof(ext),&bytes,nullptr) ||
           bytes<sizeof(ext) || ext.NumberOfDiskExtents!=1)return;
        swprintf_s(path,L"\\\\.\\PhysicalDrive%lu",ext.Extents[0].DiskNumber);
        Device disk(path);
        DEVICE_SEEK_PENALTY_DESCRIPTOR seek{};
        out.solid=disk.property(StorageDeviceSeekPenaltyProperty,&seek,sizeof(seek))>=sizeof(seek) && !seek.IncursSeekPenalty;
        if(!requestedTemp)return;
        alignas(STORAGE_TEMPERATURE_DATA_DESCRIPTOR) BYTE buf[1024]{};
        auto d=reinterpret_cast<STORAGE_TEMPERATURE_DATA_DESCRIPTOR*>(buf);
        if(disk.property(StorageDeviceTemperatureProperty,buf,sizeof(buf))<sizeof(*d) || !d->InfoCount)return;
        auto t=d->TemperatureInfo[0].Temperature;
        if(t>0 && t<=150)out.celsius=t;
    }
    void sample(ULONGLONG now,bool enabled,bool temperature,bool space){
        if(running && done.load()){
            solid=pending.solid;
            celsius=pending.celsius;
            running=false;
        }
        if(!enabled || !root[0]){
            close();retry=nextTemp=nextSpace=totalBytes=0;celsius=-1;return;
        }
        if(!temperature)celsius=-1;
        if(!running && (now>=nextTemp || temperature!=requestedTemp)){
            if(!work)work=CreateThreadpoolWork(measure,this,nullptr);
            requestedTemp=temperature;
            if(work){
                done.store(false);running=true;
                SubmitThreadpoolWork(work);
            }
            nextTemp=temperature?now+30000:now+600000;
        }
        if(!space)totalBytes=nextSpace=0;
        if(space && now>=nextSpace){
            ULARGE_INTEGER available{},total{};
            if(GetDiskFreeSpaceExW(root,&available,&total,nullptr)){
                freeBytes=available.QuadPart;totalBytes=total.QuadPart;
            }else totalBytes=0;
            nextSpace=now+60000;
        }
        if(now<retry)return;
        if((!query && !open()) || PdhCollectQueryData(query)){
            close();retry=now+15000;return;
        }
        float idle=value(0);
        busy=idle<0?-1:std::clamp(100.f-idle,0.f,100.f);
        read=value(1);write=value(2);
        latency=value(3);
        if(latency>=0)latency*=1000;
    }
};
