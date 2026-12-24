# Port Windows de bin/prospero-clang (ps5-payload-sdk), branche clang >= 20 :
# le driver ajoute lui-meme crt1.o depuis le sysroot, donc pas de crt manuel.
param(
  [Parameter(Mandatory)][string]$Out,
  [Parameter(Mandatory, ValueFromRemainingArguments)][string[]]$Args
)
$ErrorActionPreference = "Stop"
$sdk = "C:\dev\ps5-env\ps5-sdk-bin\ps5-payload-sdk"
$env:PATH = "$sdk\win;$env:USERPROFILE\scoop\apps\llvm\current\bin;$env:PATH"
$env:SCE_PROSPERO_SDK_DIR = $sdk

& clang --start-no-unused-arguments `
  -target x86_64-sie-ps5 `
  -fvisibility-nodllstorageclass=default `
  -isysroot $sdk `
  -isystem "$sdk\target\include" `
  -L "$sdk\target\lib" `
  -L "$sdk\target\user\homebrew\lib" `
  -fno-stack-protector -fno-plt -femulated-tls `
  -lc `
  --end-no-unused-arguments `
  @Args -o $Out `
  --start-no-unused-arguments `
  --sysroot $sdk `
  -lkernel_web -lSceLibcInternal -lSceNet `
  --end-no-unused-arguments
if ($LASTEXITCODE -ne 0) { throw "build failed ($LASTEXITCODE)" }
Get-Item $Out | Select-Object Name, Length
