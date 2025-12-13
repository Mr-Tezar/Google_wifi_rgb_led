#!/bin/bash
clear

REPO_DIR="$(pwd)"
BINARY_PATH="$REPO_DIR/google_wifi_rgb"
MAIN_C="$REPO_DIR/main.c"
BIN_INSTALL_PATH="/usr/bin/google_wifi_rgb"
INIT_SCRIPT="/etc/init.d/google_wifi_rgb"

echo "Welcome to Google WiFi RGB LED setup!"
echo "Choose installation mode:"
echo "1) Easy Install (default settings)"
echo "2) Custom Install (configure night dimming)"
echo "3) Uninstall (remove all changes and stop the program)"

read -p "Enter 1, 2 or 3: " MODE

if [[ "$MODE" == "3" ]]; then
    echo "Stopping Google WiFi RGB LED controller if running..."
    killall google_wifi_rgb 2>/dev/null

    echo "Disabling auto start..."
    if [ -f "$INIT_SCRIPT" ]; then
        /etc/init.d/google_wifi_rgb disable
        rm -f "$INIT_SCRIPT"
        echo "Init script removed."
    fi

    echo "Removing binary..."
    if [ -f "$BIN_INSTALL_PATH" ]; then
        rm -f "$BIN_INSTALL_PATH"
        echo "Binary removed."
    fi

    echo "Cleanup complete. Please reboot your router to finalize uninstallation."
    exit 0
fi

# Install path
if [[ "$MODE" == "2" ]]; then
    echo "Updating package list and installing GCC..."
    opkg update
    opkg install gcc
    echo "GCC installed"

    read -p "Enter night start hour (0-23, default 23): " NIGHT_START
    read -p "Enter night end hour (0-23, default 6): " NIGHT_END
    read -p "Enter night dimming factor (0.0 - 1.0, default 0.3): " DIM_FACTOR

    NIGHT_START=${NIGHT_START:-23}
    NIGHT_END=${NIGHT_END:-6}
    DIM_FACTOR=${DIM_FACTOR:-0.3}

    # Remove leading zeros to prevent octal errors
    NIGHT_START=$(echo $NIGHT_START | sed 's/^0*//')
    NIGHT_END=$(echo $NIGHT_END | sed 's/^0*//')

    echo "Applying custom settings to main.c..."
    sed -i "s/int hour = get_hour();/int hour = get_hour(); \/\/ Custom night hours: start=$NIGHT_START, end=$NIGHT_END/" $MAIN_C
    sed -i "s/return (hour >= 23 || hour < 6) ? 0.3f : 1.0f;/return (hour >= $NIGHT_START || hour < $NIGHT_END) ? $DIM_FACTOR : 1.0f;/" $MAIN_C

    echo "Compiling the program with custom settings..."
    gcc -O2 -o google_wifi_rgb main.c
else
    echo "Easy install selected."
    if [[ ! -f "$BINARY_PATH" ]]; then
        echo "Compiling binary..."
        gcc -O2 -o google_wifi_rgb main.c
    fi
fi

echo "Moving binary to $BIN_INSTALL_PATH..."
cp google_wifi_rgb "$BIN_INSTALL_PATH"
chmod +x "$BIN_INSTALL_PATH"

echo "Creating init script for auto start..."
tee "$INIT_SCRIPT" > /dev/null << 'EOF'
#!/bin/sh /etc/rc.common

START=99
STOP=10

start() {
    echo "Starting Google WiFi RGB LED controller"
    /usr/bin/google_wifi_rgb &
}

stop() {
    echo "Stopping Google WiFi RGB LED controller"
    killall google_wifi_rgb 2>/dev/null
}
EOF

chmod +x "$INIT_SCRIPT"
/etc/init.d/google_wifi_rgb enable
/etc/init.d/google_wifi_rgb start

echo "Setup complete! The RGB LED controller is now running and will start automatically on boot."
