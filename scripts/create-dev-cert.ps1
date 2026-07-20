param(
    [string]$Subject = "CN=TraceNest Local Development",
    [int]$Years = 2,
    [switch]$SkipTrust
)

$ErrorActionPreference = "Stop"

$existing = Get-ChildItem Cert:\CurrentUser\My -CodeSigningCert |
    Where-Object { $_.Subject -eq $Subject -and $_.NotAfter -gt (Get-Date).AddDays(30) } |
    Sort-Object NotAfter -Descending |
    Select-Object -First 1

if ($existing) {
    $cert = $existing
    Write-Host "Using existing development certificate: $($cert.Thumbprint)"
}
else {
    $cert = New-SelfSignedCertificate `
        -Type CodeSigningCert `
        -Subject $Subject `
        -FriendlyName "TraceNest Local Development Code Signing" `
        -CertStoreLocation "Cert:\CurrentUser\My" `
        -KeyAlgorithm RSA `
        -KeyLength 3072 `
        -KeyUsage DigitalSignature `
        -HashAlgorithm SHA256 `
        -KeyExportPolicy NonExportable `
        -NotAfter (Get-Date).AddYears($Years)

    Write-Host "Created development certificate: $($cert.Thumbprint)"
}

if (!$SkipTrust) {
    $tempCert = Join-Path $env:TEMP "TraceNest-Local-Development.cer"
    Export-Certificate -Cert $cert -FilePath $tempCert | Out-Null

    Import-Certificate -FilePath $tempCert -CertStoreLocation Cert:\CurrentUser\Root | Out-Null
    Import-Certificate -FilePath $tempCert -CertStoreLocation Cert:\CurrentUser\TrustedPublisher | Out-Null
    Remove-Item -LiteralPath $tempCert -Force

    Write-Host "Trusted the certificate for the current Windows user."
}

Write-Host "Thumbprint: $($cert.Thumbprint)"
