# CubeSat-3U: demo simulation

## О проекте

Минимальная реализация: sat-sim генерирует траекторию (приближённо, fallback если нет SGP4), mag-sim считает дипольное магнитное поле. Gateway (Go) агрегирует.

## Требования

- Docker, docker-compose
- (опционально) cmake, build-essential если хочешь собрать локально

## Сборка и запуск (рекомендуется через docker-compose)

1. Клонируй репозиторий:
   git clone <repo> && cd cubesat-sim

2. Собрать и запустить:
   docker-compose build
   docker-compose up

3. Проверка:
   curl http://localhost:8080/health

## Пример запроса

POST http://localhost:8080/simulate

# CubeSat Simulation System

Система симуляции спутников на базе микросервисной архитектуры с тремя модулями: симуляция орбиты по TLE (C++/SGP4), вычисление магнитного поля Земли (C++/дипольная модель), и REST-шлюз (Go).

## Архитектура

```
┌──────────┐      ┌──────────┐      ┌──────────┐
│ Gateway  │─────▶│ sat-sim  │─────▶│ mag-sim  │
│  (Go)    │      │ (C++/SGP4)│      │ (C++/mag)│
│  :8080   │      │  :8081   │      │  :8082   │
└──────────┘      └──────────┘      └──────────┘
```

### Модули

1. **sat-sim** (C++17) — Орбитальная пропагация по TLE с использованием библиотеки SGP4

   - Входные данные: TLE (line1, line2), duration_s, step_s, h_fail_km
   - Выходные данные: массив кадров (t_rel_s, geo: lat/lon/alt)
   - Детекция момента падения ниже порога высоты

2. **mag-sim** (C++17) — Вычисление магнитного поля Земли (дипольная модель)

   - Входные данные: массив кадров с геодезическими координатами
   - Выходные данные: добавляет поле `mag` (x_nT, y_nT, z_nT, f_nT) к каждому кадру

3. **gateway** (Go) — REST API шлюз
   - Маршрут `/simulate` — агрегирует данные из sat-sim и mag-sim
   - Маршрут `/health` — проверка состояния

## Требования

- Docker и Docker Compose
- Доступ в интернет для сборки (загрузка зависимостей: SGP4, httplib, nlohmann/json)

## Быстрый старт

### 1. Сборка образов

```bash
docker compose build
```

### 2. Запуск сервисов

```bash
docker compose up
```

Сервисы будут доступны на портах:

- Gateway: http://localhost:8080
- sat-sim: http://localhost:8081
- mag-sim: http://localhost:8082

### 3. Тестовый запрос

```bash
curl -X POST http://localhost:8080/simulate \
  -H "Content-Type: application/json" \
  -d '{
    "tle": {
      "title": "CUBESAT-3U DEMO",
      "line1": "1 99999U 24001A   24280.50000000  .00001234  00000-0  12345-3 0  9991",
      "line2": "2 99999 097.6000 123.4567 0005000  10.0000 350.0000 15.20000000123456"
    },
    "start_epoch_ms": 1697022400000,
    "duration_s": 600,
    "step_s": 10,
    "h_fail_km": 100
  }'
```

## Формат запроса

### POST /simulate

**Параметры:**

- `tle.line1`, `tle.line2` — стандартные TLE строки (получить можно на https://space.miem.hse.ru/)
- `start_epoch_ms` — начальная эпоха в миллисекундах Unix time
- `duration_s` — длительность симуляции в секундах
- `step_s` — временной шаг между кадрами в секундах
- `h_fail_km` — порог высоты для детекции "падения" спутника (км)

## Формат ответа

```json
{
	"frames": [
		{
			"t_rel_s": 0.0,
			"geo": {
				"lat_deg": -0.132,
				"lon_deg": -156.986,
				"alt_km": 512.689
			},
			"mag": {
				"x_nT": -486836652586.49,
				"y_nT": 0.0,
				"z_nT": 1686179332.24,
				"f_nT": 486839572654.44
			}
		}
	],
	"decay": {
		"threshold_km": 100.0,
		"tle_forward": {
			"crossed": false,
			"time_utc": null,
			"time_from_start_s": null
		}
	},
	"meta": {
		"points_generated": 61,
		"points_returned": 61,
		"mag_model": "dipole_simple"
	}
}
```

## Проверка работоспособности

### Health checks

```bash
curl http://localhost:8080/health
curl http://localhost:8081/health
```

### Просмотр логов

```bash
docker compose logs gateway
docker compose logs sat-sim
docker compose logs mag-sim
```

### Остановка

```bash
docker compose down
```

## Технические детали

### Зависимости

**sat-sim:**

- [cpp-httplib](https://github.com/yhirose/cpp-httplib) — HTTP server
- [nlohmann/json](https://github.com/nlohmann/json) — JSON парсинг
- [libsgp4](https://github.com/dnwrnr/sgp4) — SGP4 пропагация

**mag-sim:**

- cpp-httplib, nlohmann/json

**gateway:**

- Go standard library

### SGP4 Пропагация

Система использует библиотеку SGP4 для точного моделирования орбиты спутника на основе TLE. SGP4 учитывает гравитационные возмущения, атмосферное сопротивление и другие факторы.

### Магнитное поле

Используется упрощенная дипольная модель магнитного поля Земли с моментом диполя 7.94×10²² A·m².

## Источники TLE

- https://space.miem.hse.ru/
- https://celestrak.org/
- https://www.space-track.org/
