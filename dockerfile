
FROM ubuntu:24.04

RUN apt-get update && apt-get install -y \
    g++ \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /app

COPY . .

RUN g++ -std=c++17 -O2 main_render.cpp -o expense_tracker

EXPOSE 8080

CMD ["./expense_tracker"]
