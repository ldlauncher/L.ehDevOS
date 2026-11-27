# L.ehDevOS

Прошивка для **M5Stack Cardputer ADV**. L.ehDevOS использует собственный экран запуска приложений с разделами, поиском с клавиатуры и строкой состояния. Файловый менеджер, плеер, диктофон, редакторы и другие приложения взяты из [AdvanceOS](https://github.com/bomberman30/AdvanceOS-for-cardputer) от bomberman30. Лицензия — [MIT](LICENSE).

## Управление

| Клавиша | Действие |
| --- | --- |
| Влево / вправо | Переключить раздел Home, Audio, Studio или Tools |
| Вверх / вниз | Выбрать приложение или закреплённый файл |
| Enter | Открыть выбранный пункт |
| F | Найти приложение по части названия |
| Backspace | Удалить символ в поиске |
| I | Открыть справку о выбранном пункте |
| Esc | Закрыть окно, выйти из поиска или вернуться в Home |

В **Home** находятся закреплённые приложения и файлы. Порядок приложений меняется в **Settings → Menu Items**. Существующие файлы и настройки читаются из папки `AdvanceOS` на microSD в FAT32. Для эмуляторов положите [EmulatorV3.4.extension](EmulatorV3.4.extension) в эту папку.

## Установка

1. Скачайте полный образ `L.ehDevOS-Cardputer-ADV-full.bin` с [GitHub Releases](https://github.com/ldlauncher/L.ehDevOS/releases).
2. Установите выключатель Cardputer ADV в положение OFF. Удерживайте G0 при подключении кабеля USB-C, затем отпустите кнопку.
3. Замените `COM5` на порт устройства и запишите образ с адреса `0x0`.

   ```powershell
   python -m pip install esptool==4.9.0
   python -m esptool --chip esp32s3 --port COM5 write_flash 0x0 L.ehDevOS-Cardputer-ADV-full.bin
   ```

## Сборка из исходников

```powershell
python -m pip install platformio
python -m platformio run -d TheProject
```

Для сборки и записи через PlatformIO добавьте `-t upload` к последней команде.
