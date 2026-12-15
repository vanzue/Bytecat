#define UNICODE
#define _UNICODE
#include <windows.h>
#include <msi.h>
#include <msiquery.h>
#include <cstdio>
#include <filesystem>
#include <string>

using namespace std;
#ifdef PACKAGE_ARM64
#define MSI_PLATFORM L"Arm64;1033"
#define MSI_NAME L"Bytecat (ARM64)"
#define MSI_PRODUCT L"{7DF62087-4889-4809-AA63-48077259225D}"
#define MSI_COMPONENT L"{82C40BC0-FAA3-42CC-84F4-36522F8BE90A}"
#define MSI_FOLDER L"BCARM64|Bytecat ARM64"
#define MSI_INSTALL_KEY L"ArmInstallDir"
#define MSI_STARTUP_COMPONENT L"{EF61F257-B09D-4F63-A2BD-0480C11DFECB}"
#define MSI_STARTUP_MARK L"ArmStartupInitialized"
#else
#define MSI_PLATFORM L"x64;1033"
#define MSI_NAME L"Bytecat"
#define MSI_PRODUCT L"{564CBC2F-E31D-4057-A02E-5741DFC1938C}"
#define MSI_COMPONENT L"{40A52C62-015E-4CC0-89F6-D6481CA564A7}"
#define MSI_FOLDER L"Bytecat"
#define MSI_INSTALL_KEY L"InstallDir"
#define MSI_STARTUP_COMPONENT L"{7C411F96-DED7-4F59-9EE5-B208DCA087D3}"
#define MSI_STARTUP_MARK L"StartupInitialized"
#endif
static MSIHANDLE db;
static void check(UINT result,const wchar_t* context){
    if(!result)return;
    PMSIHANDLE err=MsiGetLastErrorRecord();
    wchar_t msg[1024]{};
    DWORD len=1024;
    if(err)MsiFormatRecordW(0,err,msg,&len);
    fwprintf(stderr,L"MSI %u %s %s\n",result,context,msg);
    exit(1);
}
static void sql(wstring query,MSIHANDLE params=0){
    PMSIHANDLE view;
    check(MsiDatabaseOpenView(db,query.c_str(),&view),query.c_str());
    check(MsiViewExecute(view,params),query.c_str());
    MsiViewClose(view);
}
static void binary(wstring table,wstring name,const wchar_t* path){
    PMSIHANDLE rec=MsiCreateRecord(1);
    check(MsiRecordSetStream(rec,1,path),path);
    sql(L"INSERT INTO `"+table+L"` (`Name`,`Data`) VALUES ('"+name+L"', ?)",rec);
}
int wmain(){
    const wchar_t* path=L"obj\\package\\Bytecat.msi";
    check(MsiOpenDatabase(path,MSIDBOPEN_CREATE,&db),path);
    {
        PMSIHANDLE sum;
        check(MsiGetSummaryInformation(db,nullptr,20,&sum),L"summary");
        auto str=[&](UINT id,const wchar_t* value){
            check(MsiSummaryInfoSetProperty(sum,id,VT_LPSTR,0,nullptr,value),value);
        };
        auto num=[&](UINT id,int value){
            check(MsiSummaryInfoSetProperty(sum,id,VT_I4,value,nullptr,nullptr),L"number");
        };
        GUID code{};wchar_t id[40]{};
        if(FAILED(CoCreateGuid(&code)))return 1;
        StringFromGUID2(code,id,40);
        str(2,L"Installation Database");str(3,L"Bytecat");str(4,L"Bytecat");str(7,MSI_PLATFORM);
        str(9,id);num(14,500);num(15,10);str(18,L"Bytecat Packager");
        check(MsiSummaryInfoPersist(sum),L"summary commit");
    }
    sql(L"CREATE TABLE `Property` (`Property` CHAR(72) NOT NULL, `Value` CHAR(0) NOT NULL LOCALIZABLE PRIMARY KEY `Property`)");
    auto prop=[](wstring key,wstring value){sql(L"INSERT INTO `Property` (`Property`,`Value`) VALUES ('"+key+L"','"+value+L"')");};
    prop(L"ProductName",MSI_NAME);prop(L"ProductLanguage",L"1033");prop(L"Manufacturer",L"Bytecat");
    prop(L"ProductVersion",L"0.18.0");prop(L"ProductCode",MSI_PRODUCT);
    prop(L"UpgradeCode",L"{0C6D6DB1-4546-4342-A203-3AC4E0675D4C}");
    prop(L"INSTALLLEVEL",L"1");prop(L"ARPPRODUCTICON",L"Bytecat.ico");prop(L"ARPNOMODIFY",L"1");
    prop(L"ARPNOREPAIR",L"1");prop(L"MSIFASTINSTALL",L"1");
    sql(L"CREATE TABLE `Directory` (`Directory` CHAR(72) NOT NULL, `Directory_Parent` CHAR(72), `DefaultDir` CHAR(255) NOT NULL LOCALIZABLE PRIMARY KEY `Directory`)");
    sql(L"INSERT INTO `Directory` (`Directory`,`DefaultDir`) VALUES ('TARGETDIR','SourceDir')");
    auto dir=[](wstring key,wstring parent,wstring dest){
        sql(L"INSERT INTO `Directory` (`Directory`,`Directory_Parent`,`DefaultDir`) VALUES ('"+key+L"','"+parent+L"','"+dest+L"')");
    };
    dir(L"LocalAppDataFolder",L"TARGETDIR",L".");dir(L"LocalPrograms",L"LocalAppDataFolder",L"Programs");
    dir(L"AppFolder",L"LocalPrograms",MSI_FOLDER);dir(L"ProgramMenuFolder",L"TARGETDIR",L".");
    sql(L"CREATE TABLE `Feature` (`Feature` CHAR(38) NOT NULL, `Feature_Parent` CHAR(38), `Title` CHAR(64) LOCALIZABLE, `Description` CHAR(255) LOCALIZABLE, `Display` SHORT, `Level` SHORT NOT NULL, `Directory_` CHAR(72), `Attributes` SHORT NOT NULL PRIMARY KEY `Feature`)");
    sql(L"INSERT INTO `Feature` (`Feature`,`Title`,`Display`,`Level`,`Directory_`,`Attributes`) VALUES ('Monitor','Bytecat',1,1,'AppFolder',0)");
    sql(L"CREATE TABLE `Component` (`Component` CHAR(72) NOT NULL, `ComponentId` CHAR(38), `Directory_` CHAR(72) NOT NULL, `Attributes` SHORT NOT NULL, `Condition` CHAR(255), `KeyPath` CHAR(72) PRIMARY KEY `Component`)");
    sql(L"INSERT INTO `Component` (`Component`,`ComponentId`,`Directory_`,`Attributes`,`KeyPath`) VALUES ('App','" MSI_COMPONENT L"','AppFolder',260,'UserKey')");
    sql(L"CREATE TABLE `FeatureComponents` (`Feature_` CHAR(38) NOT NULL, `Component_` CHAR(72) NOT NULL PRIMARY KEY `Feature_`,`Component_`)");
    sql(L"INSERT INTO `FeatureComponents` (`Feature_`,`Component_`) VALUES ('Monitor','App')");
    sql(L"CREATE TABLE `Registry` (`Registry` CHAR(72) NOT NULL, `Root` SHORT NOT NULL, `Key` CHAR(255) NOT NULL LOCALIZABLE, `Name` CHAR(255) LOCALIZABLE, `Value` CHAR(0) LOCALIZABLE, `Component_` CHAR(72) NOT NULL PRIMARY KEY `Registry`)");
    sql(L"INSERT INTO `Registry` (`Registry`,`Root`,`Key`,`Name`,`Value`,`Component_`) VALUES ('UserKey',1,'Software\\Bytecat','" MSI_INSTALL_KEY L"','[AppFolder]','App')");
    // NeverOverwrite (128) + RegistryKeyPath (4) + 64bit (256). The marker
    // survives a tray opt-out, so repair and upgrades leave that choice alone.
    sql(L"INSERT INTO `Component` (`Component`,`ComponentId`,`Directory_`,`Attributes`,`KeyPath`) VALUES ('Startup','" MSI_STARTUP_COMPONENT L"','AppFolder',388,'StartupMarker')");
    sql(L"INSERT INTO `FeatureComponents` (`Feature_`,`Component_`) VALUES ('Monitor','Startup')");
    sql(L"INSERT INTO `Registry` (`Registry`,`Root`,`Key`,`Name`,`Value`,`Component_`) VALUES ('StartupMarker',1,'Software\\Bytecat','" MSI_STARTUP_MARK L"','#1','Startup')");
    sql(L"INSERT INTO `Registry` (`Registry`,`Root`,`Key`,`Name`,`Value`,`Component_`) VALUES ('StartupRun',1,'Software\\Microsoft\\Windows\\CurrentVersion\\Run','" MSI_NAME L"','\"[#BytecatExe]\"','Startup')");
    sql(L"CREATE TABLE `File` (`File` CHAR(72) NOT NULL, `Component_` CHAR(72) NOT NULL, `FileName` CHAR(255) NOT NULL LOCALIZABLE, `FileSize` LONG NOT NULL, `Version` CHAR(72), `Language` CHAR(20), `Attributes` SHORT, `Sequence` SHORT NOT NULL PRIMARY KEY `File`)");
    auto file=[](wstring id,wstring name,wstring source,int seq){
        wstring size=to_wstring(filesystem::file_size(source));
        sql(L"INSERT INTO `File` (`File`,`Component_`,`FileName`,`FileSize`,`Attributes`,`Sequence`) VALUES ('"+id+L"','App','"+name+L"',"+size+L",512,"+to_wstring(seq)+L")");
    };
    file(L"BytecatExe",L"Bytecat.exe",L"obj\\package\\Bytecat.exe",1);
    sql(L"UPDATE `File` SET `Version`='0.18.0.0',`Language`='1033' WHERE `File`='BytecatExe'");
    file(L"CpuArt",L"CPU.PIX|CPU.pixel",L"build\\CPU.pixel",2);
    file(L"RamArt",L"RAM.PIX|RAM.pixel",L"build\\RAM.pixel",3);
    file(L"GpuArt",L"GPU.PIX|GPU.pixel",L"build\\GPU.pixel",4);
    sql(L"CREATE TABLE `Media` (`DiskId` SHORT NOT NULL, `LastSequence` SHORT NOT NULL, `DiskPrompt` CHAR(64) LOCALIZABLE, `Cabinet` CHAR(255), `VolumeLabel` CHAR(32), `Source` CHAR(72) PRIMARY KEY `DiskId`)");
    sql(L"INSERT INTO `Media` (`DiskId`,`LastSequence`,`Cabinet`) VALUES (1,4,'#Bytecat.cab')");
    binary(L"_Streams",L"Bytecat.cab",L"obj\\package\\Bytecat.cab");
    sql(L"CREATE TABLE `Icon` (`Name` CHAR(72) NOT NULL, `Data` OBJECT NOT NULL PRIMARY KEY `Name`)");
    binary(L"Icon",L"Bytecat.ico",L"packaging\\Bytecat.ico");
    sql(L"CREATE TABLE `Shortcut` (`Shortcut` CHAR(72) NOT NULL, `Directory_` CHAR(72) NOT NULL, `Name` CHAR(128) NOT NULL LOCALIZABLE, `Component_` CHAR(72) NOT NULL, `Target` CHAR(72) NOT NULL, `Arguments` CHAR(255), `Description` CHAR(255) LOCALIZABLE, `Hotkey` SHORT, `Icon_` CHAR(72), `IconIndex` SHORT, `ShowCmd` SHORT, `WkDir` CHAR(72) PRIMARY KEY `Shortcut`)");
    sql(L"INSERT INTO `Shortcut` (`Shortcut`,`Directory_`,`Name`,`Component_`,`Target`,`Description`,`WkDir`) VALUES ('BytecatLink','ProgramMenuFolder','" MSI_FOLDER L"','App','[#BytecatExe]','Bytecat Desktop Monitor','AppFolder')");
    sql(L"CREATE TABLE `InstallExecuteSequence` (`Action` CHAR(72) NOT NULL, `Condition` CHAR(255), `Sequence` SHORT PRIMARY KEY `Action`)");
    int index=0;
    for(auto action:{L"CostInitialize",L"FileCost",L"CostFinalize",L"InstallValidate",L"InstallInitialize",L"ProcessComponents",L"UnpublishFeatures",L"RemoveRegistryValues",L"RemoveShortcuts",L"RemoveFiles",L"InstallFiles",L"CreateShortcuts",L"WriteRegistryValues",L"RegisterUser",L"RegisterProduct",L"PublishFeatures",L"PublishProduct",L"InstallFinalize"}){
        sql(wstring(L"INSERT INTO `InstallExecuteSequence` (`Action`,`Sequence`) VALUES ('")+action+L"',"+to_wstring(++index*100)+L")");
    }
    check(MsiDatabaseCommit(db),L"commit");MsiCloseHandle(db);
    wchar_t absolute[MAX_PATH]{};
    GetFullPathNameW(path,MAX_PATH,absolute,nullptr);
    check(MsiVerifyPackageW(absolute),L"verify");
    puts("Verified MSI database");
}
