# SEC 3 — контроль Git-репозиториев в CMake

Учебная программа на C++17 находит вызовы `FetchContent_Declare` в `CMakeLists.txt`, извлекает имя зависимости, Git URL, тег и номер строки. Она может вывести отчёт, сформировать список разрешённых источников и проверить CMake-файл по такому списку.

## Сборка

```sh
cmake -S . -B build -DSEC3_BUILD_TESTS=ON
cmake --build build
ctest --test-dir build --output-on-failure
```

При первой сборке с тестами CMake загружает GoogleTest через FetchContent. Чтобы собрать только CLI без загрузки тестовой зависимости, используйте `-DSEC3_BUILD_TESTS=OFF`.

## Использование

```sh
build/cmake-repo-auditor scan example/CMakeLists.txt
build/cmake-repo-auditor scan example/CMakeLists.txt --json
build/cmake-repo-auditor generate example/CMakeLists.txt allowed-repositories.txt
build/cmake-repo-auditor check example/CMakeLists.txt allowed-repositories.txt
```

Команда `check` завершает работу с кодом 1, если встречен Git URL, которого нет в разрешённом списке; код 2 означает ошибку аргументов или чтения файлов. В списке допускаются комментарии с `#` и пустые строки.

## Ограничения

Анализатор обрабатывает статические вызовы `FetchContent_Declare`. Он не вычисляет переменные CMake, условия `if()`, макросы и URL, собранные во время конфигурации. Это намеренное ограничение учебной версии и предмет расширения.

## Пояснительная записка

Файл курсовой работы находится в `docs/SEC3_coursework.docx`.
Пошаговая инструкция по сборке и запуску на Windows находится в `docs/SEC3_run_guide.pdf`.

## Сборка в Windows

Откройте Developer Command Prompt for Visual Studio и выполните:

```cmd
cmake -S . -B build -G "NMake Makefiles" -DSEC3_BUILD_TESTS=ON
cmake --build build
ctest --test-dir build --output-on-failure
```

Проверено: сборка MSVC и 4 модульных теста CTest прошли успешно.

