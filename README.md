# គម្រោង PS5 Payload គំរូថ្មី (C Source Project + Web UI ភាសាខ្មែរ)

គម្រោងនេះគឺជា **គ្រោងកូដ C (Open-source Template)** សម្រាប់បង្កើត PS5 Homebrew Payload (`.elf`) ដោយប្រើ **`ps5-payload-dev/sdk`** ដែលមានមុខងារមូលដ្ឋានស្រដៀងគម្រោង daemon លើ PS5 និងមានផ្ទាំងគ្រប់គ្រង **Web UI ជាភាសាខ្មែរ**។

## រចនាសម្ព័ន្ធឯកសារ
- `src/main.c` — ចំណុចចាប់ផ្តើម (daemon loop), គ្រប់គ្រង PID lock (`/data/khmer_fg/daemon.pid`) និងសំបុត្របញ្ឈប់ (`SIGTERM`/`SIGINT`)។
- `src/config.c` & `include/config.h` — អាន និងរក្សាទុកការកំណត់នៅ `/data/khmer_fg/config.txt`។
- `src/notify.c` & `include/notify.h` — ផ្ញើសារជូនដំណឹងលើអេក្រង់ PS5 ជាភាសាខ្មែរ UTF-8 តាម `libSceNotification.sprx` (`sceNotificationSend`)។
- `src/game_watch.c` & `include/game_watch.h` — តាមដានហ្គេមដែលកំពុងបើក (`PPSA*` / `CUSA*`) តាម `sysctl` + `sceKernelGetAppInfo` ព្រមទាំងមាន hook `game_watch_on_enter()` និង `game_watch_on_exit()` សម្រាប់ដាក់កូដ patch/plugin ផ្ទាល់ខ្លួន។
- `src/web_server.c` & `include/web_server.h` — HTTP server ស្រាល (port `8090`) បម្រើ Web UI និង API (`/api/state`, `/api/config`)។
- `web/index.html` & `include/web_ui.h` — ផ្ទាំង Web UI ភាសាខ្មែរ (បំប្លែងជា C byte array រួចស្រេចក្នុង `include/web_ui.h`)។

> **ចំណាំសំខាន់៖** គម្រោងនេះជា **គ្រោងគំរូ (template)** — វាមិនរួមបញ្ចូលម៉ាស៊ីន Frame Generation / GPU shader របស់ `lpz_framegen.elf` ទេ។ អ្នកអាចបន្ថែមកូដ patch ឬមុខងារផ្ទាល់ខ្លួននៅក្នុង `game_watch_on_enter()` និង `game_watch_on_exit()`។

---

## របៀប Compile តាម GitHub Actions (មិនបាច់ដំឡើង WSL/SDK លើម៉ាស៊ីន)
គម្រោងនេះមាន workflow ស្រាប់នៅ [.github/workflows/build.yml](.github/workflows/build.yml)៖
1. បង្កើត repository ថ្មីមួយនៅលើ GitHub ហើយ upload ឯកសារទាំងអស់ក្នុងថត `ps5_khmer_payload/` ទៅ branch `main` ឬ `master`។
2. ចូលទៅផ្ទាំង **Actions** លើ GitHub repository របស់អ្នក រង់ចាំ workflow **Build PS5 Khmer Payload** ដំណើរការចប់។
3. ចុចទាញយកឯកសារ `khmer_payload` ពីផ្នែក **Artifacts** នៅខាងក្រោម ដើម្បីទទួលបាន `khmer_payload.elf`។

---

## របៀប Compile លើម៉ាស៊ីនផ្ទាល់ (Linux / WSL)
ដោយសារ `ps5-payload-dev/sdk` ដំណើរការលើ Linux/WSL អ្នកត្រូវដំឡើង SDK ជាមុន រួចដំណើរការពាក្យបញ្ជា៖

```bash
export PS5_PAYLOAD_SDK=/opt/ps5-payload-sdk
cd ps5_khmer_payload
make
```

លទ្ធផលនឹងបង្កើតឯកសារ `khmer_payload.elf`។

## របៀបប្រើប្រាស់លើ PS5
1. បញ្ជូន `khmer_payload.elf` ទៅកាន់ PS5 តាម Payload Loader (ដូចជា `elfldr` port `9021`)។
2. ពេលដំណើរការ PS5 នឹងបង្ហាញសារជូនដំណឹងជាភាសាខ្មែរជាមួយអាសយដ្ឋាន៖
   `http://<PS5_IP>:8090`
3. បើក browser លើទូរស័ព្ទ ឬកុំព្យូទ័រ ហើយចូលទៅអាសយដ្ឋាននោះ ដើម្បីមើលស្ថានភាពហ្គេម និងកែប្រែការកំណត់ជាភាសាខ្មែរ។
