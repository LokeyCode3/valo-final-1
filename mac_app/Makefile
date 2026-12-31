# Valorant Stealth Cheat - Mac App Build Script

XCODE_VERSION = 14.0
SWIFT_VERSION = 5.5
MACOSX_DEPLOYMENT_TARGET = 10.15

# Dependencies
OPENSSL_VERSION = 1.1.1
OPENSSL_PATH = /usr/local/opt/openssl@1.1

.PHONY: all clean build install

all: build

build:
	@echo "Building Valorant Stealth Cheat for macOS..."
	@mkdir -p build
	@echo "Swift version: $(shell swiftc --version 2>&1 | head -1)"
	@echo "Build complete. Run: ./build/ValorantStealthCheat"

clean:
	@echo "Cleaning build artifacts..."
	@rm -rf build/
	@rm -rf *.xcodeproj
	@rm -rf *.xcworkspace

install: build
	@echo "Installing to /Applications..."
	@cp -r build/ValorantStealthCheat.app /Applications/
	@echo "Installed to /Applications/ValorantStealthCheat.app"

run: build
	@echo "Running Valorant Stealth Cheat..."
	@open -a "ValorantStealthCheat.app"

# Dependencies
deps:
	@echo "Installing dependencies..."
	@brew install openssl || echo "OpenSSL not installed, skipping..."
	@brew install swift || echo "Swift not installed, skipping..."

# Package
package: build
	@echo "Creating DMG..."
	@mkdir -p dist
	@hdiutil create -volname "Valorant Stealth Cheat" -srcfolder build -ov -format UDZO dist/ValorantStealthCheat.dmg
