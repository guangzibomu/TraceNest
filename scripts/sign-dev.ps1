param(
    [Parameter(Mandatory = $true)]
    [string]$Path,
    [string]$Subject = "CN=TraceNest Local Development"
)

$ErrorActionPreference = "Stop"

if (!(Test-Path $Path)) {
    throw "File not found: $Path"
}

$cert = Get-ChildItem Cert:\CurrentUser\My -CodeSigningCert |
    Where-Object { $_.Subject -eq $Subject -and $_.NotAfter -gt (Get-Date) } |
    Sort-Object NotAfter -Descending |
    Select-Object -First 1

if (!$cert) {
    throw "Development certificate not found. Run scripts\create-dev-cert.ps1 first."
}

$signature = Set-AuthenticodeSignature -FilePath $Path -Certificate $cert -HashAlgorithm SHA256
if ($signature.Status -ne "Valid") {
    throw "Signing failed or signature is not trusted locally. Status: $($signature.Status). Message: $($signature.StatusMessage)"
}

$verified = Get-AuthenticodeSignature -FilePath $Path
if ($verified.Status -ne "Valid") {
    throw "Signature verification failed. Status: $($verified.Status). Message: $($verified.StatusMessage)"
}

Write-Host "Signed and verified: $Path"
Write-Host "Signer: $($verified.SignerCertificate.Subject)"
Write-Host "Thumbprint: $($verified.SignerCertificate.Thumbprint)"
