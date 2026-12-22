# Pinned to the two verified 0.23.0 installer payloads. Recheck both pins if the candidate changes.
[CmdletBinding(DefaultParameterSetName='Store')]
param(
    [Parameter(Mandatory,ParameterSetName='Preview')][switch]$Preview,
    [Parameter(Mandatory,ParameterSetName='Store')][ValidateNotNullOrEmpty()][string]$IdentityName,
    [Parameter(Mandatory,ParameterSetName='Store')][ValidateNotNullOrEmpty()][string]$Publisher,
    [Parameter(Mandatory,ParameterSetName='Store')][ValidateNotNullOrEmpty()][string]$PublisherDisplayName,
    [string]$DisplayName='Bytecat'
)
$ErrorActionPreference='Stop'
Set-StrictMode -Version Latest
Push-Location (Split-Path $PSScriptRoot)
try {
    if($Preview){
        $IdentityName='Bytecat.LocalPreview'
        $Publisher='CN=Bytecat.LocalPreview'
        $PublisherDisplayName='Local preview'
    }elseif($IdentityName -eq 'Bytecat.LocalPreview' -or $Publisher -notlike 'CN=*'){
        throw 'Use the exact Partner Center product identity.'
    }
    $version='1.23.0.0'
    $sdk=Get-ChildItem -Path "${env:ProgramFiles(x86)}\Windows Kits\10\bin\10.*\x64\makeappx.exe" |
        Sort-Object { [version]$_.Directory.Parent.Name } -Descending | Select-Object -First 1
    if(!$sdk){throw 'Install the Windows SDK with MakeAppx.'}
    $work=(New-Item -ItemType Directory -Path ("obj\Store-"+[guid]::NewGuid())).FullName
    $out=if($Preview){'obj\Store-Preview'}else{'dist\Store'}
    $out=(New-Item -Path $out -ItemType Directory -Force).FullName
    $art=Join-Path $work 'Assets'
    & "$env:windir\Microsoft.NET\Framework64\v4.0.30319\csc.exe" /nologo /optimize+ "/out:$work\StoreIcons.exe" packaging\Icons.cs
    if($LASTEXITCODE){throw 'Icon compiler failed'}
    & "$work\StoreIcons.exe" $art
    if($LASTEXITCODE){throw 'Asset generation failed'}
    $hashes=@{
        x64='70B5B9363460B4C8048145FC3DBAD35961E4A9AFFCD65D255AE547E05207CC9A'
        arm64='DF4D3DAA33DE539935014D02649FE1DE036D6F9149C4A3C4318241FCECF87933'
    }
    $packages=New-Item -Path "$work\packages" -ItemType Directory
    foreach($arch in 'x64','arm64'){
        $suffix=if($arch -eq 'arm64'){'-arm64'}else{''}
        $exe="build\Bytecat-0.23.0$suffix.exe"
        if((Get-FileHash -LiteralPath $exe).Hash -ne $hashes[$arch]){
            throw "Unexpected $arch binary. Use the verified release payload."
        }
        $stage=New-Item -Path "$work\$arch" -ItemType Directory
        Copy-Item -LiteralPath $exe -Destination "$stage\Bytecat.exe"
        Copy-Item -LiteralPath 'assets\CPU.pixel','assets\GPU.pixel','assets\RAM.pixel' -Destination $stage.FullName
        Copy-Item -LiteralPath $art -Destination $stage.FullName -Recurse
        [xml]$manifest=Get-Content -Raw -LiteralPath 'packaging\StoreManifest.xml'
        $manifest.Package.Identity.Name=$IdentityName
        $manifest.Package.Identity.Publisher=$Publisher
        $manifest.Package.Identity.Version=$version
        $manifest.Package.Identity.ProcessorArchitecture=$arch
        $manifest.Package.Properties.DisplayName=$DisplayName
        $manifest.Package.Properties.PublisherDisplayName=$PublisherDisplayName
        $manifest.Package.Applications.Application.VisualElements.DisplayName=$DisplayName
        $manifest.Package.Applications.Application.Extensions.Extension.StartupTask.DisplayName=$DisplayName
        $manifest.Save("$stage\AppxManifest.xml")
        $pkg="$packages\Bytecat-$version-$arch.msix"
        & $sdk.FullName pack /o /d $stage.FullName /p $pkg | Out-Host
        if($LASTEXITCODE){throw "MakeAppx pack failed for $arch"}
        & $sdk.FullName unpack /o /p $pkg /d "$work\checked-$arch" | Out-Host
        if($LASTEXITCODE -or (Get-FileHash -LiteralPath "$work\checked-$arch\Bytecat.exe").Hash -ne $hashes[$arch]){
            throw "Package verification failed for $arch"
        }
    }
    $label=if($Preview){'LocalPreview-NOT-FOR-SUBMISSION'}else{'Store'}
    $bundle="$work\Bytecat-$version-$label.msixbundle"
    & $sdk.FullName bundle /o /d $packages.FullName /bv $version /p $bundle | Out-Host
    if($LASTEXITCODE){throw 'MakeAppx bundle failed'}
    & $sdk.FullName unbundle /o /p $bundle /d "$work\unbundled" | Out-Host
    if($LASTEXITCODE){throw 'MakeAppx unbundle failed'}
    foreach($file in Get-ChildItem -LiteralPath $packages.FullName -Filter '*.msix'){
        if((Get-FileHash $file.FullName).Hash -ne (Get-FileHash "$work\unbundled\$($file.Name)").Hash){
            throw 'Bundled package differs from input'
        }
    }
    Copy-Item -LiteralPath $bundle -Destination $out
    Copy-Item -LiteralPath "$art\Logo300.png" -Destination "$out\Bytecat-300.png"
    Write-Host "Both MSIX payloads verified in $out"
    if($Preview){Write-Warning 'Local identity only. Do not upload this bundle.'}
} finally {Pop-Location}
