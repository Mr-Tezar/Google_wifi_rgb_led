
# Google WiFi RGB LED Controller for OpenWrt

This project allows you to control the RGB LEDs on Google WiFi or similar routers, offering lighting modes like **Smooth** and **Breathing**.

---

## Requirements

1. OpenWrt installed on your router  
2. Root access via SSH  
3. Internet connection on the router for package installation  

---

## Installing Git on OpenWrt

To install Git, log in via SSH and run:

```bash
opkg update
opkg install git git-http
````

---

## Cloning the Repository

Navigate to the folder where you want to install the project and clone the repository:

```bash
cd /root
git clone https://github.com/Mr-Tezar/Google_wifi_rgb_led.git
cd Google_wifi_rgb_led
```

> If the repository is already cloned, use `git pull` to update it.

---

## Installing and Running the Program

### 1. Run the setup script

The `setup_autostart.sh` script handles installation, compilation, and auto-start configuration automatically:

```bash
chmod +x setup_autostart.sh
./setup_autostart.sh
```

### 2. Choose installation mode

* **Easy Install:** Default settings, no changes
* **Custom Install:** Configure **night start/end hours** and **dimming factor**

> The script will interactively ask for your settings, apply them to `main.c`, and compile the program.

### 3. Auto Start Activation

The script automatically moves the binary to `/usr/bin`, creates an init script, and enables it to start the program on boot.

---

## Uninstalling the Program

To remove the program and revert all changes:

```bash
./setup_autostart.sh
```

Then select **3) Uninstall**.

* Stops the running program
* Removes the binary and init script
* Displays a message to **reboot your router** to complete uninstallation.

---

## Managing LED Modes

To change LED modes (`smooth`, `breathing`, `off`), edit or use the `/tmp/led_mode` file:

```bash
echo "breathing" > /tmp/led_mode
echo "smooth" > /tmp/led_mode
echo "off" > /tmp/led_mode
```

The program automatically monitors this file and updates the LED mode accordingly.

---

## Important Notes

* Ensure `/usr/bin/google_wifi_rgb` and `/etc/init.d/google_wifi_rgb` exist and are executable.
* For advanced configuration, modify `main.c` and recompile before rebooting or running the program again.
* No physical button on the router is used; LED modes are controlled only via the file or script.

---

This setup makes installing and managing the RGB LED controller on OpenWrt simple and safe.
