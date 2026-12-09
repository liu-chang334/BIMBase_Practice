param(
    [Parameter(Mandatory = $true)][string] $Source,
    [Parameter(Mandatory = $true)][string] $Destination
)

$ErrorActionPreference = 'Stop'
$utf8 = [Text.UTF8Encoding]::new($false, $true)
$sourceText = [IO.File]::ReadAllText($Source, $utf8)
[xml] $definition = $sourceText
if ($definition.DocumentElement.LocalName -ne 'PKPMSchema') {
    throw 'Expected PKPMSchema as the document root.'
}

# The V1.6 SDK sample stores UTF-8 XML bytes XOR 0x32.
$bytes = $utf8.GetBytes($sourceText)
for ($i = 0; $i -lt $bytes.Length; ++$i) {
    $bytes[$i] = $bytes[$i] -bxor 0x32
}
[IO.File]::WriteAllBytes($Destination, $bytes)
