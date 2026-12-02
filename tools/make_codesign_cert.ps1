# Creates a self-signed code-signing certificate.
#   certs/cppstubgenerater-codesign.cer  -> commit to the repository (public part)
#   cppstubgenerater-codesign.pfx        -> keep private; store base64 in the
#                                           WINDOWS_CODESIGN_PFX_BASE64 secret and the
#                                           password in WINDOWS_CODESIGN_PFX_PASSWORD
param([Parameter(Mandatory)][securestring]$Password)
$ErrorActionPreference = 'Stop'
$cert = New-SelfSignedCertificate -Type CodeSigningCert -Subject 'CN=CppStubGenerater (fangface-hub)' `
  -KeyAlgorithm RSA -KeyLength 3072 -HashAlgorithm SHA256 -NotAfter (Get-Date).AddYears(5) `
  -CertStoreLocation Cert:\CurrentUser\My
New-Item -ItemType Directory -Force certs | Out-Null
Export-Certificate -Cert $cert -FilePath certs\cppstubgenerater-codesign.cer | Out-Null
Export-PfxCertificate -Cert $cert -FilePath cppstubgenerater-codesign.pfx -Password $Password | Out-Null
[Convert]::ToBase64String([IO.File]::ReadAllBytes('cppstubgenerater-codesign.pfx')) |
  Set-Content cppstubgenerater-codesign.pfx.base64
Write-Host "Thumbprint: $($cert.Thumbprint)"
