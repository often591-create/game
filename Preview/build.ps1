$ErrorActionPreference = 'Stop'
Set-Location -LiteralPath $PSScriptRoot
$sdk = if ($env:ANDROID_HOME) { $env:ANDROID_HOME } else { Join-Path $env:USERPROFILE 'AppData\Local\Android\Sdk' }
if (!$env:JAVA_HOME) { $env:JAVA_HOME = 'C:\Program Files\Android\Android Studio\jbr' }
$bin = Join-Path $sdk 'build-tools\36.0.0'
$jar = Join-Path $sdk 'platforms\android-36\android.jar'
$env:PATH = "$env:JAVA_HOME\bin;$bin;$env:PATH"
function Invoke-BuildStage([string]$tool, [string[]]$params) {
    & $tool @params
    if ($LASTEXITCODE -ne 0) {throw "$tool ended with $LASTEXITCODE"}
}
$null=New-Item -ItemType Directory -Force build,build/classes
# javac exports the exact Java constants and native signatures used by the Android bridge.
$sources = (Get-ChildItem -LiteralPath src -Filter '*.java' -File | Sort-Object Name).FullName
$sources += (Get-ChildItem -LiteralPath ../Source/NeonDrive/Android -Filter 'DriveReport*.java' -File).FullName
Invoke-BuildStage javac.exe (@('-encoding','UTF-8','-source','8','-target','8','-classpath',$jar,'-h','build/jni','-d','build/classes') + $sources)
if(!($env:NEON_REUSE -eq '1')){& .\native.ps1}
Invoke-BuildStage aapt2.exe @('compile','--dir','res','-o','build/res.zip')
Invoke-BuildStage aapt2.exe @('link','-o','build/unsigned.apk','-I',$jar,'--manifest','AndroidManifest.xml','-A','assets','build/res.zip')
Invoke-BuildStage jar.exe @('cf','build/flight.jar','-C','build/classes','.')
Invoke-BuildStage java.exe @('-cp',"$bin\lib\d8.jar",'com.android.tools.r8.D8','--min-api','29','--lib',$jar,'--output','build','build/flight.jar')
Invoke-BuildStage jar.exe @('uf','build/unsigned.apk','-C','build','classes.dex','-C','build','lib')
Invoke-BuildStage zipalign.exe @('-f','4','build/unsigned.apk','build/aligned.apk')
$key=$env:NEON_DEBUG_KEYSTORE ?? 'build/neon-debug.jks'
if (!(Test-Path -LiteralPath $key)) {
    if ($env:NEON_DEBUG_KEYSTORE) {throw 'Configured development keystore is missing'}
    Invoke-BuildStage keytool.exe @('-genkeypair','-keystore','build/neon-debug.jks','-storepass','android','-keypass','android','-alias','neondev','-keyalg','RSA','-keysize','2048','-validity','7300','-dname','CN=Neon Development')
}
Invoke-BuildStage java.exe @('-jar',"$bin\lib\apksigner.jar",'sign','--ks',$key,'--ks-pass','pass:android','--out','NeonDrive.apk','build/aligned.apk')
Invoke-BuildStage java.exe @('-jar',"$bin\lib\apksigner.jar",'verify','--verbose','NeonDrive.apk')
Get-FileHash NeonDrive.apk
