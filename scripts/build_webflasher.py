Import("env")

import glob
import json
import os
import re
import shutil
import subprocess

# Must match AppConfig::FLASH_LANG_SEED_OFFSET in include/config.h (start of unused spiffs partition)
LANG_SEED_OFFSET = 0xC90000
# default_16MB.csv: the user's settings (NVS) live at 0x9000..0xE000 and must never be part of a web flash
NVS_OFFSET = 0x9000
OTADATA_OFFSET = 0xE000
APP_OFFSET = 0x10000
LANGUAGES = [
    ("de", 0, "Deutsch"),
    ("en", 1, "English"),
    ("es", 2, "Español"),
    ("zh", 3, "中文"),
]


def read_fw_version(project_dir: str) -> str:
    cfg_path = os.path.join(project_dir, "include", "config.h")
    if os.path.exists(cfg_path):
        with open(cfg_path, "r", encoding="utf-8") as fh:
            match = re.search(r'FW_VERSION\s*=\s*"([^"]+)"', fh.read())
            if match:
                return match.group(1)
    return "1.0.0"


def write_lang_seed_blob(path: str, lang_id: int) -> None:
    # 4096-byte flash sector: "M5BFLANG" + lang_id + (lang_id ^ 0xA5) + 0xFF padding
    data = bytearray(b"\xff" * 4096)
    data[0:8] = b"M5BFLANG"
    data[8] = lang_id & 0xFF
    data[9] = (lang_id ^ 0xA5) & 0xFF
    with open(path, "wb") as fh:
        fh.write(data)


def build_webflasher_artifacts(source, target, env):
    project_dir = env.subst("$PROJECT_DIR")
    firmware_bin = str(target[0])
    out_dir = os.path.join(project_dir, "docs", "firmware")
    docs_dir = os.path.join(project_dir, "docs")
    os.makedirs(out_dir, exist_ok=True)

    version = read_fw_version(project_dir)
    ota_name = f"fieldbuddy-cores3-ota-v{version}.bin"
    merged_name = f"fieldbuddy-cores3-merged-v{version}.bin"
    boot_name = f"fieldbuddy-cores3-boot-v{version}.bin"
    otadata_name = f"fieldbuddy-cores3-otadata-v{version}.bin"

    # Remove old unversioned or previous-version binaries so docs/firmware stays clean
    for pattern in (
        "fieldbuddy-cores3-ota.bin",
        "fieldbuddy-cores3-ota-v*.bin",
        "fieldbuddy-cores3-merged.bin",
        "fieldbuddy-cores3-merged-v*.bin",
        "fieldbuddy-cores3-boot-v*.bin",
        "fieldbuddy-cores3-otadata-v*.bin",
    ):
        for old_path in glob.glob(os.path.join(out_dir, pattern)):
            if os.path.basename(old_path) not in (ota_name, merged_name, boot_name, otadata_name):
                try:
                    os.remove(old_path)
                except OSError:
                    pass

    ota_bin = os.path.join(out_dir, ota_name)
    merged_bin = os.path.join(out_dir, merged_name)
    manifest_path = os.path.join(docs_dir, "manifest.json")

    # 1. Copy standalone app image for wireless Web-OTA updates (http://fieldbuddy.local)
    shutil.copy2(firmware_bin, ota_bin)

    # 2. Collect exact flash offsets from PlatformIO / espressif32 board config
    flash_images = []
    for offset, img_path in env.get("FLASH_EXTRA_IMAGES", []):
        flash_images.append((str(offset), env.subst(str(img_path))))

    app_offset = env.subst("$ESP32_APP_OFFSET") or "0x10000"
    flash_images.append((str(app_offset), firmware_bin))

    esptool_pkg = env.PioPlatform().get_package_dir("tool-esptoolpy")
    esptool_py = os.path.join(esptool_pkg, "esptool.py")
    python_exe = env.subst("$PYTHONEXE")

    board = env.BoardConfig()
    # IMPORTANT: PlatformIO converts qio/qout -> dio for ESP32-S3 bootloader flashing!
    flash_mode = env.subst("${__get_board_flash_mode(__env__)}") or "dio"
    flash_freq = board.get("build.f_flash", "80000000L")
    if str(flash_freq).startswith("80"):
        flash_freq_arg = "80m"
    elif str(flash_freq).startswith("40"):
        flash_freq_arg = "40m"
    else:
        flash_freq_arg = "80m"

    cmd = [
        python_exe,
        esptool_py,
        "--chip", "esp32s3",
        "merge_bin",
        "-o", merged_bin,
        "--flash_mode", flash_mode,
        "--flash_freq", flash_freq_arg,
        "--flash_size", "16MB",
    ]
    for offset, path in flash_images:
        cmd.extend([offset, path])

    print(f"[WebFlasher] Creating merged ESP32-S3 binary (flash_mode={flash_mode}, freq={flash_freq_arg})...")
    subprocess.check_call(cmd)

    # Sanity-check merged image header matches bootloader flash mode byte
    with open(merged_bin, "rb") as fh:
        hdr = fh.read(4)
    if len(hdr) < 4 or hdr[0] != 0xE9 or hdr[2] != 0x02:
        raise RuntimeError(
            f"Unexpected merged binary header {[hex(b) for b in hdr]} (expected 0xe9, *, 0x02 for DIO boot)"
        )

    # Split the verified image into parts around NVS, so USB updates keep all user settings
    with open(merged_bin, "rb") as fh:
        merged = fh.read()
    with open(ota_bin, "rb") as fh:
        app = fh.read()
    if merged[NVS_OFFSET:OTADATA_OFFSET].strip(b"\xff") or merged[APP_OFFSET:] != app:
        raise RuntimeError("Unexpected flash layout: NVS / app offsets do not match default_16MB.csv")
    with open(os.path.join(out_dir, boot_name), "wb") as fh:
        fh.write(merged[:NVS_OFFSET])  # bootloader + partition table
    with open(os.path.join(out_dir, otadata_name), "wb") as fh:
        fh.write(merged[OTADATA_OFFSET:APP_OFFSET])  # boot slot selection -> app0

    # 3. Write 4KB language seed blobs & per-language ESP Web Tools manifests
    for code, lang_id, label in LANGUAGES:
        seed_bin = os.path.join(out_dir, f"lang_{code}.bin")
        write_lang_seed_blob(seed_bin, lang_id)

        lang_manifest = {
            "name": f"FieldBuddy – FPV Field Station ({label})",
            "version": version,
            "ota": f"firmware/{ota_name}",
            # True = ask first. False makes ESP Web Tools erase the whole chip (incl. settings) unasked!
            "new_install_prompt_erase": True,
            "builds": [
                {
                    "chipFamily": "ESP32-S3",
                    "parts": [
                        {"path": f"firmware/{boot_name}", "offset": 0},
                        {"path": f"firmware/{otadata_name}", "offset": OTADATA_OFFSET},
                        {"path": f"firmware/{ota_name}", "offset": APP_OFFSET},
                        {
                            "path": f"firmware/lang_{code}.bin",
                            "offset": LANG_SEED_OFFSET,
                        },
                    ],
                }
            ],
        }

        per_lang_path = os.path.join(docs_dir, f"manifest_{code}.json")
        with open(per_lang_path, "w", encoding="utf-8") as fh:
            json.dump(lang_manifest, fh, indent=2, ensure_ascii=False)
            fh.write("\n")

        if code == "de":
            with open(manifest_path, "w", encoding="utf-8") as fh:
                json.dump(lang_manifest, fh, indent=2, ensure_ascii=False)
                fh.write("\n")

    print(f"[WebFlasher] Ready: {merged_bin}")
    print(f"[WebFlasher] OTA:   {ota_bin}")
    print(f"[WebFlasher] Manifests updated (v{version}): de, en, es, zh")


env.AddPostAction("$BUILD_DIR/${PROGNAME}.bin", build_webflasher_artifacts)
