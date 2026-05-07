# 💬 DialogHelper Bot

Telegram-бот на C++, который помогает формулировать сообщения в переписке.
Генерирует 3 варианта фразы с оценкой удачности и вероятностью ответа.

## Что умеет

- 📋 Принимает историю переписки для анализа контекста
- ✏️ Понимает расплывчатые намерения («хочу отказать но вежливо»)
- 🎨 6 тонов на выбор: дружелюбный, деловой, игривый, мягкий, прямой, любой
- 📊 Оценка удачности формулировки (0–100)
- 🎯 Вероятность получить ответ (0–100%)
- 💭 Прогноз реакции собеседника
- 🔄 Уточнение и корректировка вариантов

## Стек

| Компонент       | Технология        |
|-----------------|-------------------|
| Язык            | C++17             |
| Telegram API    | tgbot-cpp         |
| AI              | OpenAI GPT-4o-mini|
| HTTP            | libcurl           |
| JSON            | nlohmann/json     |
| Сборка          | CMake             |

## Структура проекта

```
dialog_bot/
├── CMakeLists.txt
├── Dockerfile
├── build.sh
├── include/
│   ├── openai_client.h     # Клиент OpenAI API
│   ├── dialog_analyzer.h   # Управление сессиями, форматирование
│   └── bot_handler.h       # Telegram bot, машина состояний
└── src/
    ├── main.cpp            # Точка входа
    ├── openai_client.cpp   # HTTP запросы, парсинг ответа AI
    ├── dialog_analyzer.cpp # Форматирование результата
    └── bot_handler.cpp     # Обработчики команд и сообщений
```

## Быстрый старт

### Вариант 1: Локальная сборка

```bash
# 1. Установи зависимости (Ubuntu/Debian)
sudo apt-get install -y cmake g++ libcurl4-openssl-dev \
    libssl-dev libboost-system-dev git

# 2. Собери проект
chmod +x build.sh && ./build.sh

# 3. Запусти
export TELEGRAM_BOT_TOKEN=ваш_токен_от_BotFather
export OPENAI_API_KEY=ваш_ключ_openai
./build/dialog_bot
```

### Вариант 2: Docker

```bash
docker build -t dialog_bot .
docker run -e TELEGRAM_BOT_TOKEN=... -e OPENAI_API_KEY=... dialog_bot
```

## Как получить токены

**Telegram Bot Token:**
1. Напиши @BotFather в Telegram
2. Команда `/newbot`
3. Скопируй токен

**OpenAI API Key:**
1. Зайди на https://platform.openai.com
2. API Keys → Create new secret key
3. Скопируй ключ

## Машина состояний пользователя

```
IDLE → /new → WAITING_HISTORY
WAITING_HISTORY → (вставил переписку) → WAITING_INTENT
WAITING_INTENT → (что хочет сказать) → WAITING_TONE
WAITING_TONE → (выбрал тон) → SHOWING_RESULTS
SHOWING_RESULTS → (уточнение) → SHOWING_RESULTS
любое состояние → /new → IDLE
```

## Пример диалога с ботом

```
Пользователь: /new
Бот: Вставь историю переписки...

Пользователь: [вставляет переписку]
Бот: Что хочешь сказать?

Пользователь: хочу перенести встречу
Бот: [кнопки выбора тона]

Пользователь: [нажимает "Мягкий"]
Бот:
  1️⃣ «Привет! Можем перенести встречу на другой день?»
     📊 Удачность: 82/100 [████████░░]
     🟢 Вероятность ответа: 85%

  2️⃣ «Извини, у меня появились дела — можем сдвинуть?»
     📊 Удачность: 76/100 [███████░░░]
     🟡 Вероятность ответа: 70%
     ...
```
