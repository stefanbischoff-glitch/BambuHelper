"""Build the ESP-IDF RGB driver with underrun-only restart on Elecrow."""
import hashlib
from pathlib import Path
from urllib.request import urlopen

Import("env")

# Match the IDF revision in the Arduino 3.3.6 SDK for this board. Keep the
# private interfaces in sync with the linked SDK, including their licenses.
REVISION = "f56bea3d1f42f7ad30bb2fa6ff1f64341f0d938c"
SOURCE_ROOT = f"https://raw.githubusercontent.com/espressif/esp-idf/{REVISION}/components/esp_lcd/"
FILES = {
    "rgb/esp_lcd_panel_rgb.c":
        "eab4844a88cf27e1156af7e64edb834e2aa137d28fa7bef406ee20238dc6ebee",
    "rgb/rgb_lcd_rotation_sw.h":
        "c623989c33f0d43015cd215f79490b95850f02212dece6e0941a23a591bcdf9b",
    "interface/esp_lcd_panel_interface.h":
        "ae55e202a291a95cdfdeeacbaa9702013678f70d66b2283e8ee544054a1d92ff",
    "priv_include/esp_lcd_common.h":
        "bbff1d2b72f1f6b255112557a45fef28ce3be5d652541f1203fdc403225b085c",
}
build_dir = Path(env.subst("$BUILD_DIR"))
sdk_sources = build_dir / "elecrow-rgb-idf"
sdk_sources.mkdir(parents=True, exist_ok=True)

for relative_path, expected_sha in FILES.items():
    source_file = sdk_sources / (Path(relative_path).name + ".upstream")
    if not source_file.is_file():
        with urlopen(SOURCE_ROOT + relative_path, timeout=30) as response:
            original = response.read()
        if hashlib.sha256(original).hexdigest() != expected_sha:
            raise RuntimeError(f"Unexpected ESP-IDF source contents for {relative_path}")
        source_file.write_bytes(original)
    original = source_file.read_bytes()
    if hashlib.sha256(original).hexdigest() != expected_sha:
        raise RuntimeError(f"Unexpected ESP-IDF source contents for {relative_path}")

    destination = sdk_sources / Path(relative_path).name
    if destination.suffix == ".c":
        # The precompiled SDK opts into forced restarts. A late restart can
        # itself shift a frame. Select the upstream on-demand/underrun path.
        original = original.replace(b"#if CONFIG_LCD_RGB_RESTART_IN_VSYNC\n",
                                    b"#if 0  // Elecrow: restart only on request or underrun\n")
    if not destination.is_file() or destination.read_bytes() != original:
        destination.write_bytes(original)

env.BuildSources(str(build_dir / "elecrow-rgb-obj"), str(sdk_sources), "+<esp_lcd_panel_rgb.c>")
