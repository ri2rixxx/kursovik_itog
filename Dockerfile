FROM ubuntu:22.04

ENV DEBIAN_FRONTEND=noninteractive

RUN apt-get update && apt-get install -y \
    build-essential \
    cmake \
    libsfml-dev \
    libsqlite3-dev \
    fonts-dejavu \
    file \
    wget \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /app
COPY . .

# СОЗДАЕМ ПАПКИ
RUN mkdir -p database feedback assets

# СБОРКА
RUN mkdir -p build && cd build && \
    cmake .. && \
    make -j$(nproc)

# ТЕСТОВЫЕ ДАННЫЕ (опционально)
RUN echo "=== CREATING TEST DATA ===" && \
    echo "Creating test achievement file..." && \
    echo "PLAYER:testuser" > /app/database/achievements_testuser.dat && \
    echo "TOTAL_SCORE:150" >> /app/database/achievements_testuser.dat && \
    echo "UNLOCKED_COUNT:3" >> /app/database/achievements_testuser.dat && \
    echo "ACHIEVEMENT:0,First Step,Play your first game,0,1,1,1,🎮" >> /app/database/achievements_testuser.dat && \
    echo "ACHIEVEMENT:1,Perfect Game,Find all pairs with minimum moves,1,1,3,3,⭐" >> /app/database/achievements_testuser.dat

CMD ["./build/memory_game"]
