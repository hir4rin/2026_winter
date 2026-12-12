# リポジトリの直下を http://localhost:8765/ で見せる簡単なサーバー(モックをブラウザで確かめる用)
param([int]$Port = 8765)
$root = (Resolve-Path (Join-Path (Split-Path -Parent $MyInvocation.MyCommand.Path) "..\..")).Path
$types = @{ ".html" = "text/html; charset=utf-8"; ".js" = "text/javascript; charset=utf-8"; ".png" = "image/png"; ".jpg" = "image/jpeg"; ".css" = "text/css"; ".mp4" = "video/mp4" }
$l = New-Object System.Net.HttpListener
$l.Prefixes.Add("http://localhost:$Port/")
$l.Start()
"serving $root on http://localhost:$Port/"
while ($l.IsListening) {
	$c = $l.GetContext()
	$p = Join-Path $root ([Uri]::UnescapeDataString($c.Request.Url.AbsolutePath.TrimStart("/")))
	try {
		if (Test-Path $p -PathType Leaf) {
			$b = [IO.File]::ReadAllBytes($p)
			$ext = [IO.Path]::GetExtension($p).ToLower()
			if ($types.ContainsKey($ext)) { $c.Response.ContentType = $types[$ext] }
			$c.Response.OutputStream.Write($b, 0, $b.Length)
		} else { $c.Response.StatusCode = 404 }
	} catch {}
	$c.Response.Close()
}
