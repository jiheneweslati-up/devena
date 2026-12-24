@echo off
setlocal EnableDelayedExpansion
rem Devena - installe ce qu'il faut pour la reconnaissance faciale :
rem   0. Python 3.12 (via winget) s'il n'y a pas de vrai Python sur le PC
rem   1. les bibliotheques Python opencv-python et numpy (pip)
rem   2. les deux modeles OpenCV Zoo (YuNet ~230 Ko, SFace ~37 Mo) dans faceid\models
rem Ne touche pas a la base de donnees.

cd /d "%~dp0"
call :trouver_python
if not defined PY (
    echo [0/2] Python n'est pas installe : installation de Python 3.12 avec winget...
    where winget >nul 2>nul || (echo ERREUR : winget est absent. Installez Python depuis python.org. & goto :err)
    winget install -e --id Python.Python.3.12 --scope user --silent --accept-package-agreements --accept-source-agreements
    call :trouver_python
)
if not defined PY (echo ERREUR : Python reste introuvable apres l'installation. & goto :err)
echo Python utilise : !PY!
"!PY!" --version

echo [1/2] Installation de opencv-python et numpy...
"!PY!" -m pip install --upgrade opencv-python numpy || goto :err

echo [2/2] Telechargement des modeles...
if not exist models mkdir models
curl -L --fail -o models\face_detection_yunet_2023mar.onnx https://github.com/opencv/opencv_zoo/raw/main/models/face_detection_yunet/face_detection_yunet_2023mar.onnx || goto :err
curl -L --fail -o models\face_recognition_sface_2021dec.onnx https://github.com/opencv/opencv_zoo/raw/main/models/face_recognition_sface/face_recognition_sface_2021dec.onnx || goto :err
for %%F in (models\face_detection_yunet_2023mar.onnx) do if %%~zF LSS 100000 (echo ERREUR : modele YuNet incomplet. & goto :err)
for %%F in (models\face_recognition_sface_2021dec.onnx) do if %%~zF LSS 1000000 (echo ERREUR : modele SFace incomplet. & goto :err)

echo.
echo TERMINE : la reconnaissance faciale est prete.
goto :fin

rem ---- cherche un Python qui fonctionne vraiment (pas le raccourci du Microsoft Store)
:trouver_python
set "PY="
for /d %%D in ("%LOCALAPPDATA%\Programs\Python\Python3*") do if exist "%%D\python.exe" set "PY=%%D\python.exe"
if defined PY goto :eof
for /d %%D in ("%ProgramFiles%\Python3*") do if exist "%%D\python.exe" set "PY=%%D\python.exe"
if defined PY goto :eof
for /f "delims=" %%P in ('where python 2^>nul') do (
    if not defined PY (
        "%%P" --version >nul 2>nul && set "PY=%%P"
    )
)
goto :eof

:err
echo.
echo ECHEC a l'etape ci-dessus. Copiez ce texte et envoyez-le a Claude.

:fin
echo.
pause
