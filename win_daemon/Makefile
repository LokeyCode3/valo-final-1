# Valorant Stealth Cheat - Windows Daemon Build Script

# Compiler settings
CC = cl
CFLAGS = /O2 /W3 /DWIN32 /D_WIN32_WINNT=0x600 /DWINVER=0x600
LIBS = ws2_32.lib bcrypt.lib user32.lib gdi32.lib

# Shield Mode kernel driver (built separately with the Windows Driver Kit)
SHIELD_DIR = shield
SHIELD_SYS = build\shield.sys

# Output
TARGET = ValorantDaemon.exe

.PHONY: all clean build shield install-shield uninstall-shield install run deps package test

all: build

build:
	@echo "Building Valorant Stealth Daemon for Windows..."
	@if not exist build mkdir build
	@cl $(CFLAGS) /Fe:build/ValorantDaemon.exe src/main.c shield/shield_loader.c /link $(LIBS)
	@echo "Build complete. Run: build\ValorantDaemon.exe"

# --- Shield Mode kernel driver ---------------------------------------------
# Requires the Windows Driver Kit. Run from a "x64 Native Tools Command
# Prompt for VS". Produces build\shield.sys.
shield:
	@echo "Building Shield Mode kernel driver..."
	@if not exist build mkdir build
	@cd $(SHIELD_DIR) && call build_shield.bat
	@echo "Shield driver built: $(SHIELD_SYS)"

install-shield: shield
	@echo "Installing Shield Mode kernel driver (must be Administrator)..."
	@cd $(SHIELD_DIR) && call install_shield.bat

uninstall-shield:
	@echo "Removing Shield Mode kernel driver..."
	@cd $(SHIELD_DIR) && call uninstall_shield.bat

clean:
	@echo "Cleaning build artifacts..."
	@if exist build rmdir /s /q build
	@echo "Clean complete."

install: build
	@echo "Installing to C:\Program Files\ValorantStealth..."
	@copy /Y "build\ValorantDaemon.exe" "C:\Program Files\ValorantStealth\ValorantDaemon.exe"
	@if exist "$(SHIELD_SYS)" copy /Y "$(SHIELD_SYS)" "C:\Program Files\ValorantStealth\" >nul 2>&1
	@copy /Y "MinHook.dll" "C:\Program Files\ValorantStealth\" >nul 2>&1
	@echo "Installed to C:\Program Files\ValorantStealth\"

run: build
	@echo "Running Valorant Stealth Daemon..."
	@start "Valorant Stealth Daemon" "build\ValorantDaemon.exe"

deps:
	@echo "Daemon is self-contained (BCrypt + Winsock)."
	@echo "Shield Mode additionally requires the Windows Driver Kit (WDK)."

package: build
	@echo "Creating installer package..."
	@mkdir -p dist
	@copy /Y "build\ValorantDaemon.exe" "dist\"
	@if exist "$(SHIELD_SYS)" copy /Y "$(SHIELD_SYS)" "dist\"
	@copy /Y "MinHook.dll" "dist\"
	@copy /Y "install_windows.bat" "dist\"
	@copy /Y "run_windows.bat" "dist\"
	@copy /Y "$(SHIELD_DIR)\install_shield.bat" "dist\"
	@copy /Y "$(SHIELD_DIR)\uninstall_shield.bat" "dist\"
	@echo "Installer package created in dist/"

# Test build
test: build
	@echo "Running tests..."
	@echo "Check: build\ValorantDaemon.exe exists"
	@if exist "build\ValorantDaemon.exe" echo "Test passed: Daemon built successfully"
	@if exist "$(SHIELD_SYS)" echo "Shield driver present: $(SHIELD_SYS)"
	@if not exist "$(SHIELD_SYS)" echo "Shield driver NOT built - run 'make shield'"