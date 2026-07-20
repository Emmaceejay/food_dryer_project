Import("env")

# Full-chip erase before every upload, so WiFi credentials (stored by the
# ESP-IDF WiFi driver / WiFiManager) and all our Preferences/NVS namespaces
# (auth token, MQTT broker config, cycle checkpoint) never survive a reflash
# during development.
def erase_before_upload(source, target, env):
    print("[erase_before_upload] Erasing flash before upload...")
    env.Execute("pio run -t erase -e " + env["PIOENV"])

env.AddPreAction("upload", erase_before_upload)
