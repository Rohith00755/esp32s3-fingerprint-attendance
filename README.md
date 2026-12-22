# ESP32-S3 fingerprint attendance

An R307 matches fingerprints on the sensor. The ESP32-S3 sends the matched slot number over HTTPS to Google Apps Script, which records a daily shift in Google Sheets. Fingerprint images and templates stay on the sensor.

> **Reconstruction** · The [enrollment utility](firmware/Enroll/Enroll.ino) was adapted from a recovered February 3 Arduino build. The [attendance firmware](firmware/Attendance/Attendance.ino) and [Apps Script](apps-script/Code.gs) were recreated from project notes. This revision has not been validated on hardware or deployed to a live sheet.

```mermaid
flowchart LR
  A[R307] -->|UART1| B[ESP32-S3]
  B -->|HTTPS POST| C[Apps Script]
  C -->|Locked update| D[Private sheet]
  C -->|Result| B
  B --> E[RGB indicator]
```

## Hardware

| Signal | ESP32-S3 DevKitC-1 |
| --- | --- |
| R307 TX | GPIO15 RX |
| R307 RX | GPIO16 TX |
| R307 ground | Common GND |
| Onboard RGB | GPIO48 on the project board |

Use 57600 baud, 8N1. Check the module supply and UART logic levels against your board specifications before wiring.

## Try it with a separate test system

1. Install the ESP32 Arduino core 3.x and Adafruit Fingerprint Sensor Library. Select the ESP32-S3 board. Use an empty test sensor. The enrollment utility uses the updated UART pins, leaves the matching threshold unchanged and asks for an explicit slot. At 115200 baud send **E12** for unused slot 12, follow the prompts and send **V** with a finger on the reader. Enrollment writes persistent sensor storage.
2. Create a private spreadsheet with an **Attendance** tab. Set the spreadsheet timezone to Asia/Kolkata. Add these headers in row 1 and format D and E as date/time and G as a number.

   | Date | EmpID | Name | IN | OUT | Status | WorkHours | Month |
   | --- | --- | --- | --- | --- | --- | --- | --- |

3. Copy both files from [apps-script](apps-script) into a new Apps Script project. Set Script Properties **SHEET_ID** to the test spreadsheet ID, **DEVICE_TOKEN** to a fresh random 64-character hex string and **SLOT_12** to a test alias such as Demo12. Add one SLOT property per authorized slot. Run **testRules** before deployment.
4. Authorize the script for your test sheet. Deploy as a web app running as the owner with access for the device without interactive sign-in. The endpoint is internet-facing and authenticates requests with the shared token. Install a five-minute time trigger for **closeOpenShifts**.
5. Copy [secrets.example.h](firmware/Attendance/secrets.example.h) to **secrets.h** beside Attendance.ino. Fill in the Wi-Fi settings, web app /exec URL, matching token and trusted root certificates for both Google hosts. Keep this file local. Flash Attendance.ino and allow Wi-Fi and clock sync to complete.

## Expected behavior

The first scan opens a shift. Lift the finger before scanning again. A second scan within 60 seconds is ignored. The next eligible scan closes the shift. Further scans that day cannot reopen it. The scheduled job records 22:00 IST for missing checkouts, even if the trigger runs late.

Green indicates a confirmed IN or OUT. Red means no confirmation, including rejected scans or network errors. Check the sheet after a timeout because the write may have succeeded. There is no offline queue.

## Verification and limits

Seven [rule cases](apps-script/Tests.gs) cover check-in, the cooldown boundary, checkout, completed shifts and the daily cutoff. They passed in a local JavaScript harness with a simulated IST date formatter. Hardware, TLS, sheet writes and scheduled execution still need integration testing.

Use synthetic aliases for demos. Keep credentials, biometric data, sheet exports and compiled firmware out of version control. The shared token can be extracted from a device with physical access. This prototype assumes a single shift per day and reads the full sheet per scan.
