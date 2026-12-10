@echo off
rem Abre o sistema do Hotel em uma janela de console com suporte a cores e acentos
chcp 65001 >nul
cd /d "%~dp0"
hotel.exe
