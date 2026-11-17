#include <iostream>
#include <vector>
#include <algorithm>
#include <random>
#include <ctime>
#include <limits>
#include <iomanip>

using namespace std;

const int INF = 1e9; // Обозначение отсутствия дороги между городами

// Структура для представления особи (маршрута)
struct Individual {
    vector<int> path;
    int fitness; // Длина маршрута (чем меньше, тем лучше)

    bool operator<(const Individual& other) const {
        return fitness < other.fitness;
    }
};

class TSPGenetic {
private:
    vector<vector<int>> adjMatrix;
    int numCities;
    mt19937 rng;

public:
    TSPGenetic() : numCities(0) {
        rng.seed(static_cast<unsigned int>(time(nullptr)));
    }

    // Инициализация графа с картинки (5 городов)
    void loadTestGraph5() {
        numCities = 5;
        adjMatrix = {
            {0,  25, 40, 31, 27},
            {5,  0,  17, 30, 25},
            {19, 15, 0,  6,  1 },
            {9,  50, 24, 0,  6 },
            {22, 8,  7,  10, 0 }
        };
    }

    // Загрузка расширенного графа (8 городов для сдачи лабораторной)
    void loadExtendedGraph8() {
        numCities = 8;
        adjMatrix = {
            {0,  25, 40, 31, 27, 15, 35, 20},
            {5,  0,  17, 30, 25, 18, 12, 28},
            {19, 15, 0,  6,  1,  22, 14, 19},
            {9,  50, 24, 0,  6,  11, 29, 16},
            {22, 8,  7,  10, 0,  24, 17, 13},
            {14, 19, 21, 13, 26, 0,  9,  23},
            {32, 11, 16, 27, 15, 10, 0,  18},
            {21, 26, 18, 14, 12, 25, 19, 0 }
        };
    }

    // Добавление нового города
    void addCity() {
        numCities++;
        for (auto& row : adjMatrix) {
            row.push_back(INF);
        }
        vector<int> newRow(numCities, INF);
        newRow[numCities - 1] = 0;
        adjMatrix.push_back(newRow);
        cout << "Город " << numCities << " добавлен. Не забудьте добавить дороги!\n";
    }

    // Удаление города (по номеру от 1 до N)
    void removeCity(int cityIndex) {
        int idx = cityIndex - 1;
        if (idx < 0 || idx >= numCities) {
            cout << "Некорректный номер города.\n";
            return;
        }
        adjMatrix.erase(adjMatrix.begin() + idx);
        for (auto& row : adjMatrix) {
            row.erase(row.begin() + idx);
        }
        numCities--;
        cout << "Город " << cityIndex << " удален.\n";
    }

    // Добавление или изменение дороги (направленной)
    void setRoad(int from, int to, int weight) {
        if (from < 1 || from > numCities || to < 1 || to > numCities || from == to) {
            cout << "Некорректные номера городов.\n";
            return;
        }
        adjMatrix[from - 1][to - 1] = weight;
        cout << "Дорога " << from << " -> " << to << " весом " << weight << " установлена.\n";
    }

    // Удаление дороги
    void removeRoad(int from, int to) {
        setRoad(from, to, INF);
    }

    // Вывод матрицы смежности
    void printGraph() {
        cout << "\nТекущая матрица расстояний (" << numCities << " городов):\n    ";
        for (int i = 0; i < numCities; ++i) cout << setw(4) << i + 1;
            cout << "\n";
        for (int i = 0; i < numCities; ++i) {
            cout << setw(3) << i + 1 << "|";
            for (int j = 0; j < numCities; ++j) {
                if (adjMatrix[i][j] >= INF) cout << setw(4) << "-";
                else cout << setw(4) << adjMatrix[i][j];
            }
            cout << "\n";
        }
    }

    // Подсчет длины маршрута (замкнутого цикла с возвратом в 1-й город)
    int calculateFitness(const vector<int>& path) {
        int totalDist = 0;
        for (size_t i = 0; i < path.size() - 1; ++i) {
            int w = adjMatrix[path[i]][path[i + 1]];
            if (w >= INF) return INF;
            totalDist += w;
        }
        // Возврат в начальный город
        int backW = adjMatrix[path.back()][path[0]];
        if (backW >= INF) return INF;
        totalDist += backW;

        return totalDist;
    }

    // Генерация случайного маршрута (фиксируем город 0 как стартовый)
    Individual createRandomIndividual() {
        Individual ind;
        for (int i = 0; i < numCities; ++i) {
            ind.path.push_back(i);
        }
        // Перемешиваем все города, кроме стартового (индекс 0)
        shuffle(ind.path.begin() + 1, ind.path.end(), rng);
        ind.fitness = calculateFitness(ind.path);
        return ind;
    }

    // Упорядоченное скрещивание (Order Crossover - OX1)
    pair<Individual, Individual> crossover(const Individual& p1, const Individual& p2) {
        int n = numCities;
        Individual c1, c2;
        c1.path.assign(n, -1);
        c2.path.assign(n, -1);

        // Стартовый город всегда 0
        c1.path[0] = 0;
        c2.path[0] = 0;

        uniform_int_distribution<int> dist(1, n - 1);
        int start = dist(rng);
        int end = dist(rng);
        if (start > end) swap(start, end);

        // Копируем сегмент от родителей
        for (int i = start; i <= end; ++i) {
            c1.path[i] = p1.path[i];
            c2.path[i] = p2.path[i];
        }

        // Заполняем оставшиеся позиции для потомка 1 из родителя 2
        int currIdx = (end + 1 == n) ? 1 : end + 1;
        for (int i = 1; i <= n; ++i) {
            int p2Idx = (end + i) % n;
            if (p2Idx == 0) continue;
            int city = p2.path[p2Idx];
            if (find(c1.path.begin(), c1.path.end(), city) == c1.path.end()) {
                c1.path[currIdx] = city;
                currIdx++;
                if (currIdx == n) currIdx = 1;
            }
        }

        // Заполняем оставшиеся позиции для потомка 2 из родителя 1
        currIdx = (end + 1 == n) ? 1 : end + 1;
        for (int i = 1; i <= n; ++i) {
            int p1Idx = (end + i) % n;
            if (p1Idx == 0) continue;
            int city = p1.path[p1Idx];
            if (find(c2.path.begin(), c2.path.end(), city) == c2.path.end()) {
                c2.path[currIdx] = city;
                currIdx++;
                if (currIdx == n) currIdx = 1;
            }
        }

        c1.fitness = calculateFitness(c1.path);
        c2.fitness = calculateFitness(c2.path);
        return {c1, c2};
    }

    // Мутация (обмен двух случайных городов местами)
    void mutate(Individual& ind, double mutationRate) {
        uniform_real_distribution<double> prob(0.0, 100.0);
        if (prob(rng) < mutationRate && numCities > 2) {
            uniform_int_distribution<int> dist(1, numCities - 1);
            int idx1 = dist(rng);
            int idx2 = dist(rng);
            swap(ind.path[idx1], ind.path[idx2]);
            ind.fitness = calculateFitness(ind.path);
        }
    }

    // Турнирный отбор
    Individual selectParent(const vector<Individual>& pop) {
        uniform_int_distribution<int> dist(0, pop.size() - 1);
        Individual best = pop[dist(rng)];
        for (int i = 0; i < 2; ++i) { // Турнир из 3 особей
            Individual candidate = pop[dist(rng)];
            if (candidate.fitness < best.fitness) {
                best = candidate;
            }
        }
        return best;
    }

    // Запуск генетического алгоритма
    void runGA(int popSize, int offspringPairs, int generations, double mutationRate) {
        if (numCities < 3) {
            cout << "Недостаточно городов для запуска алгоритма.\n";
            return;
        }

        // 1. Создание начальной популяции
        vector<Individual> population;
        for (int i = 0; i < popSize; ++i) {
            population.push_back(createRandomIndividual());
        }
        sort(population.begin(), population.end());

        cout << "\n=== Старт эволюции ===\n";

        // 2. Цикл по поколениям (эволюциям)
        for (int gen = 1; gen <= generations; ++gen) {
            vector<Individual> nextGen = population; // Элитизм: сохраняем текущих особей

            // Генерация потомков (2 родителя -> 2 потомка)
            for (int i = 0; i < offspringPairs; ++i) {
                Individual p1 = selectParent(population);
                Individual p2 = selectParent(population);

                auto children = crossover(p1, p2);
                mutate(children.first, mutationRate);
                mutate(children.second, mutationRate);

                nextGen.push_back(children.first);
                nextGen.push_back(children.second);
            }

            // Отбор лучших особей для сохранения размера популяции
            sort(nextGen.begin(), nextGen.end());
            nextGen.resize(popSize);
            population = nextGen;

            // Вывод информации на каждом этапе эволюции
            cout << "Популяция #" << setw(3) << gen << " | ";
            if (population[0].fitness >= INF) {
                cout << "Маршрут не найден (разрыв графа)\n";
            } else {
                cout << "Длина: " << setw(4) << population[0].fitness << " | Маршрут: ";
                for (int city : population[0].path) {
                    cout << (city + 1) << " -> ";
                }
                cout << (population[0].path[0] + 1) << "\n";
            }
        }
    }
};

int main() {
    system("chcp 65001 > nul");

    TSPGenetic tsp;
    tsp.loadTestGraph5(); // По умолчанию загружаем тестовый граф с картинки

    int choice;
    while (true) {
        cout << "\n--- МЕНЮ ---\n";
        cout << "1. Загрузить тестовый граф (5 городов с картинки)\n";
        cout << "2. Загрузить расширенный граф (8 городов)\n";
        cout << "3. Показать матрицу графа\n";
        cout << "4. Добавить город\n";
        cout << "5. Удалить город\n";
        cout << "6. Добавить/изменить дорогу\n";
        cout << "7. Удалить дорогу\n";
        cout << "8. Запустить генетический алгоритм\n";
        cout << "0. Выход\n";
        cout << "Выберите действие: ";
        cin >> choice;

        if (choice == 0) break;

        switch (choice) {
        case 1:
            tsp.loadTestGraph5();
            cout << "Загружен тестовый граф (5 городов).\n";
            break;
        case 2:
            tsp.loadExtendedGraph8();
            cout << "Загружен расширенный граф (8 городов).\n";
            break;
        case 3:
            tsp.printGraph();
            break;
        case 4:
            tsp.addCity();
            break;
        case 5: {
            int c;
            cout << "Введите номер города для удаления: ";
            cin >> c;
            tsp.removeCity(c);
            break;
        }
        case 6: {
            int u, v, w;
            cout << "Введите начальный город, конечный город и вес дороги: ";
            cin >> u >> v >> w;
            tsp.setRoad(u, v, w);
            break;
        }
        case 7: {
            int u, v;
            cout << "Введите начальный и конечный город для удаления дороги: ";
            cin >> u >> v;
            tsp.removeRoad(u, v);
            break;
        }
        case 8: {
            int popSize, pairs, generations;
            double mutationRate;
            cout << "Введите начальный размер популяции: ";
            cin >> popSize;
            cout << "Введите количество пар для скрещивания (1 пара = 2 потомка): ";
            cin >> pairs;
            cout << "Введите количество эволюций (поколений): ";
            cin >> generations;
            cout << "Введите процент мутаций (0 - 100): ";
            cin >> mutationRate;
            tsp.runGA(popSize, pairs, generations, mutationRate);
            break;
        }
        default:
            cout << "Неверный ввод.\n";
        }
    }
    return 0;
}