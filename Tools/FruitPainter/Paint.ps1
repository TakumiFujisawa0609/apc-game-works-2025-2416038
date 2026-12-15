# 油絵風の果物の絵（クイズのお題）を作り直す。PowerShell で実行する（.NET の System.Drawing を使うので追加のインストールは不要）
#   powershell -ExecutionPolicy Bypass -File Tools\FruitPainter\Paint.ps1
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
$out = Join-Path $here '..\..\AGS冬\Resource\Texture\Fruit'
Add-Type -Path (Join-Path $here 'OilFruit.cs') -ReferencedAssemblies System.Drawing
# 種（seed）を変えると筆の置き方が変わる
$seeds = @{ Apple = 11; Banana = 23; Grape = 37; Pear = 51 }
foreach ($fruit in 'Apple', 'Banana', 'Grape', 'Pear') {
    [OilFruit]::Render($fruit, (Join-Path $out "$fruit.png"), $seeds[$fruit])
    "$fruit.png"
}
