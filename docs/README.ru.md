# DRIVECLUB — Split Screen Mod

![DRIVECLUB Split-Screen Mod](images/driveclub-red-shield.png)

Гоняйте вдвоём на одном компьютере. Первый игрок видит верхнюю половину экрана, второй — нижнюю. Каждый выбирает свою машину.

[![Релиз](https://img.shields.io/github/v/release/nuvsyakoetakoe/driveclub-split-screen?label=release)](https://github.com/nuvsyakoetakoe/driveclub-split-screen/releases/latest) [![Загрузки](https://img.shields.io/github/downloads/nuvsyakoetakoe/driveclub-split-screen/total)](https://github.com/nuvsyakoetakoe/driveclub-split-screen/releases) [![Лицензия](https://img.shields.io/badge/license-GPLv2-blue)](../LICENSE)

**[Скачать мод](https://github.com/nuvsyakoetakoe/driveclub-split-screen/releases/latest)** · [Установка](#установка) · [Сообщить об ошибке](#сообщить-об-ошибке) · **[English](../README.md)**

<p align="center">
  Если вам нравится мод, буду благодарен за поддержку. Спасибо!<br><br>
  <a href="https://boosty.to/nuvsyakoetakoe"><picture><source media="(prefers-color-scheme: dark)" srcset="https://thirteenag.github.io/img/buttons/boosty-dark.svg"><img src="https://thirteenag.github.io/img/buttons/boosty.svg" width="250" alt="Поддержать nuvsyakoetakoe на Boosty"></picture></a>
</p>

## Возможности

- Локальная гонка для двух игроков на одном экране.
- Отдельный выбор машины для каждого игрока.
- Настройка имён и устройств ввода.
- Назначение клавиш клавиатуры.
- Выбор страны, трассы, погоды и параметров заезда через игровое меню.
- Интерфейс мода на русском и английском.

## Видео

### [▶ Смотреть видео на YouTube](https://www.youtube.com/watch?v=RQVw9Cz-y9Y)

[![Смотреть DRIVECLUB Split Screen на YouTube](https://img.youtube.com/vi/RQVw9Cz-y9Y/maxresdefault.jpg)](https://www.youtube.com/watch?v=RQVw9Cz-y9Y)

## Требования

Windows x64, **порт DRIVECLUB 0.4.2, 0.5.0 или 0.5.1**, установленная игра **CUSA00003 с обновлением 1.28**. Если порт только что установлен, пройдите первоначальную настройку и один раз откройте обычный заезд.

## Установка

1. Закройте игру и лаунчер.
2. Скачайте **ZIP-архив для Windows x64** из [последнего релиза](https://github.com/nuvsyakoetakoe/driveclub-split-screen/releases/latest).
3. Распакуйте весь ZIP в отдельную папку. Сохраните установщик для удаления мода.
4. Откройте **SplitScreen-Setup.exe**, выберите **Русский** и нажмите **Установить**.
5. Выберите **DriveClub.exe** в папке порта. Установщик сохранит резервную копию исходного лаунчера.
6. Для порта 0.4.2 или 0.5.0 нажмите **Обновить и установить**. Установщик обновит весь порт до 0.5.1 без интернета, используя обновление из комплекта. На 0.5.1 установится только мод. При отмене файлы останутся без изменений.
7. После подтверждения установки откройте тот же **DriveClub.exe** и запустите игру обычным способом.

## Первая гонка

1. В меню **Drive** откройте **Split Screen**.
2. В настройках режима задайте имена, устройства ввода и клавиши. Можно играть с клавиатурой и геймпадом.
3. Выберите **Гонка**, страну, трассу, условия окружающей среды и параметры заезда. Нажмите **Играть**.
4. Сначала машину выбирает первый игрок, затем второй. После этого загружается гонка.

## Язык

Установщик открывается на английском. Для русского интерфейса выберите **Русский** в списке языков.

Мод использует русский язык, если в лаунчере выбран русский, и английский при любом другом выборе. Язык можно сменить перед следующим запуском без переустановки мода. Штатные экраны игры продолжают использовать выбранный язык игры.

## Удаление

Закройте игру и лаунчер. Откройте **SplitScreen-Setup.exe**, выберите **Русский**, нажмите **Удалить** и выберите тот же **DriveClub.exe**. Установщик восстановит исходный лаунчер. Сохранения игры и настройки игроков Split Screen сохранятся. Удаление мода не откатывает версию порта: останется 0.5.1.

## Сообщить об ошибке

[Создайте баг-репорт](https://github.com/nuvsyakoetakoe/driveclub-split-screen/issues/new?template=bug_report.yml). Укажите версии мода и порта, трассу, настройки графики, устройства ввода и шаги воспроизведения. По возможности приложите скриншот или видео.

## Авторство и лицензия

Автор оригинального мода — **[nuvsyakoetakoe](https://github.com/nuvsyakoetakoe)**. Copyright © 2026 nuvsyakoetakoe.

Оригинальный код Split Screen распространяется под **[GNU GPL версии 2](../LICENSE)**. Лаунчер включает код [DRIVECLUB Recomp](https://github.com/OverkillLabs3/driveclub-recomp), его [лицензия](../research/upstream/driveclub-042/LICENSE) сохранена. Для сторонних компонентов сохраняются указанные в них авторство и лицензии. Права на DRIVECLUB и материалы игры принадлежат их правообладателям.

Для работы с геймпадами используется SDL3 под [лицензией zlib](../Notices/SDL3.txt).

[Сборка из исходников](../BUILD.txt) · [Русская инструкция](../README-ru.txt) · [English installation instructions](../README-en.txt)

Мод предоставляется «как есть». Его работоспособность на вашей системе не гарантируется.
