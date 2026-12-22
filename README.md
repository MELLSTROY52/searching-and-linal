search engine

консольный поисковый движок на c++17 программа умеет индексировать документы разных форматов исправлять опечатки в запросах и искать ответы как по точному совпадению слов так и по смыслу через векторные представления


что умеет проект

читает документы из файлов json csv и xlsx
разбивает текст на токены и приводит его к единому виду
исправляет опечатки в отдельных словах с помощью расстояния левенштейна
учитывает контекст при исправлении запросов с помощью n граммной языковой модели и линейной интерполяции вероятностей веса подбираются через em алгоритм
сортирует найденные документы по частоте вхождения слов из запроса
выполняет семантический векторный поиск на базе библиотеки faiss


что понадобится для сборки
компилятор с поддержкой c++17
cmake версии 3 15 или выше
git
openmp
библиотеки blas и lapack они нужны для работы faiss

как собрать проект
склонируйте репозиторий вместе с подмодулями и запустите сборку через cmake
git clone --recurse-submodules https://github.com/MELLSTROY52/searching-and-linal.git
cd searching-and-linal
cmake -S . -B build

cmake --build build -j 4


примеры использования 
./build/apps/main --docs data/science.csv data/technology.xlsx data/stories.json --query "quartz" --top 3

./build/apps/main --docs data/car_vs_cat.csv --index index --query "i feed a car" --top 6

вот все 
git clone --recurse-submodules https://github.com/MELLSTROY52/searching-and-linal.git
cd searching-and-linal
cmake -S . -B build
cmake --build build -j 4

какк пересобрать проект

Для добавления нового формата необходимо:
В файле parser.hpp создать новый класс, наследующийся от DocumentReader
В файле parser.cpp реализовать метод read, который считывает файл и преобразует его содержимое в объекты Document
В файле main.cpp добавить проверку расширения нового формата и создание соответствующего парсера
Пересобрать проект

else if (ext == ".txt") {
    reader = std::make_unique<Reader_for_txt>();
}
в качяестве примера для txt