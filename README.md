# ESP32 DHT11 to Supabase
From an esp32 with Platformio with two dht11 sensors, temperature and humidity are sent to a database in Supabase.

minute by minute.

| id     | date       | hours | minutes | temperatureC | humidityporc | temperatureC2 | humidityporc2 |
|---------|------------|-------|---------|--------------|--------------|---------------|---------------|
| 4776    | 2025-05-01 | 20    | 0       | 23.0         | 70           | 20.8          | 75            |
| 4777    | 2025-05-01 | 20    | 1       | 22.0         | 71           | 20.9          | 75            |
| 4778    | 2025-05-01 | 20    | 2       | 22.0         | 71           | 20.9          | 74            |
| 4779    | 2025-05-01 | 20    | 3       | 22.0         | 71           | 20.9          | 74            |
| ...     | ...        | ...   | ...     | ...          | ...          | ...           | ...           |
| 533046  | 2026-05-01 | 19    | 59      | 24.8         | 62           | 22.2          | 63            |
| 533047  | 2026-05-01 | 20    | 0       | 24.8         | 62           | 22.2          | 63            |
| 533048  | 2026-05-01 | 20    | 1       | 24.8         | 62           | 22.2          | 63            |
| 533049  | 2026-05-01 | 20    | 2       | 24.8         | 62           | 22.2          | 63            |

```csv
id,date,hours,minutes,temperatureC,humidityporc,temperatureC2,humidityporc2
4776,2025-05-01,20,0,23.0,70,20.8,75
4777,2025-05-01,20,1,22.0,71,20.9,75
4778,2025-05-01,20,2,22.0,71,20.9,74
4779,2025-05-01,20,3,22.0,71,20.9,74
...
...
...
533046,2026-05-01,19,59,24.8,62,22.2,63
533047,2026-05-01,20,0,24.8,62,22.2,63
533048,2026-05-01,20,1,24.8,62,22.2,63
533049,2026-05-01,20,2,24.8,62,22.2,63
```
# DRIVERS ESP32
The drivers for working with the ESP32 can be downloaded from the following page [SILICON LABS CP210x USB to UART Bridge VCP Drivers](https://www.silabs.com/software-and-tools/usb-to-uart-bridge-vcp-drivers?tab=downloads)
Select if windows **CP210x Windows Drivers**

### 📄 License

This project is licensed under the MIT License - see the [LICENSE](LICENSE) file for details.

---

## 👨‍💻 Author / Autor

**Diego Ivan Perea Montealegre**

- GitHub: [@diegoperea20](https://github.com/diegoperea20)

---

Created by [Diego Ivan Perea Montealegre](https://github.com/diegoperea20)
