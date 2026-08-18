# 1. Build the app (from the repo root, with MSVC env set)
cmd /c '"C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat" >nul && cmake --build build'

# 2. Copy the exe to the dist folder
Copy-Item "build\EQOFitter.exe" "dist\" -Force

# 3. Run windeployqt to pull in all dependencies
C:\Qt\6.10.3\msvc2022_64\bin\windeployqt.exe --qmldir qml dist\EQOFitter.exe

# 4. (Optional) Clean up stuff you don't need
Remove-Item "dist\opengl*", "dist\imageformats\*svg*" -Recurse -ErrorAction SilentlyContinue

# 5. Zip it
Compress-Archive "dist" "EQOFitter-v0.1.0.zip" -Force