# Valorant Stealth Cheat - Windows Daemon Build Script

# Compiler settings
CC = cl
CFLAGS = /O2 /W3 /DWIN32 /D_WIN32_WINNT=0x600 /DWINVER=0x600
LIBS = ws2_32.lib bcrypt.lib user32.lib gdi32.lib

# Output
TARGET = ValorantDaemon.exe

.PHONY: all clean build install run deps package

all: build

build:
	@echo "Building Valorant Stealth Daemon for Windows..."
	@if not exist build mkdir build
	@cl $(CFLAGS) /Fe:build/ValorantDaemon.exe src/main.c /link $(LIBS)
	@echo "Build complete. Run: build\ValorantDaemon.exe"

clean:
	@echo "Cleaning build artifacts..."
	@if exist build rmdir /s /q build
	@echo "Clean complete."

install: build
	@echo "Installing to C:\Program Files\ValorantStealth..."
	@copy /Y "build\ValorantDaemon.exe" "C:\Program Files\ValorantStealth\ValorantDaemon.exe"
	@copy /Y "MinHook.dll" "C:\Program Files\ValorantStealth\" >nul 2>&1
	@echo "Installed to C:\Program Files\ValorantStealth\"

run: build
	@echo "Running Valorant Stealth Daemon..."
	@start "Valorant Stealth Daemon" "build\ValorantDaemon.exe"

deps:
	@echo "No external dependencies - daemon is self-contained (BCrypt + Winsock)."

package: build
	@echo "Creating installer package..."
	@mkdir -p dist
	@copy /Y "build\ValorantDaemon.exe" "dist\"
	@copy /Y "MinHook.dll" "dist\"
	@copy /Y "install_windows.bat" "dist\"
	@copy /Y "run_windows.bat" "dist\"
	@echo "Installer package created in dist/"

# Test build
test: build
	@echo "Running tests..."
	@echo "Check: build\ValorantDaemon.exe exists"
	@if exist "build\ValorantDaemon.exe" echo "Test passed: Daemon built successfully"
