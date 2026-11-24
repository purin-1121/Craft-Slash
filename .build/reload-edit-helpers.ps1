function ReadSource { param($p)
 [IO.File]::ReadAllText((Join-Path $pwd $p)).Replace("`r`n","`n")  }
function WriteSource { param($p, $s)
 $dest=Join-Path $pwd $p; $backup=Join-Path $pwd ('.build/reload-backup/'+$p); if((Test-Path $dest) -and !(Test-Path $backup)) { [IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($backup)) > $null; [IO.File]::Copy($dest,$backup) }; [IO.File]::WriteAllText($dest,$s.Replace("`r`n","`n").Replace("`n","`r`n"),[Text.UTF8Encoding]::new($true))  }
