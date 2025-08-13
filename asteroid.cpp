#include <SFML/Graphics.hpp>
#include <cmath>
#include <cstdlib>  // for rand()
#include <SFML/Audio.hpp>

#define MAX_BULLETS 50
#define MAX_ASTEROIDS 3
#define MAX_EXPLOSIONS 20

float degToRad(float degrees) {
    return degrees * 3.14159f / 180.0f;
}

bool isColliding(const sf::Vector2f& a, float ar, const sf::Vector2f& b, float br) {
    float dx = a.x - b.x;
    float dy = a.y - b.y;
    float distance = std::sqrt(dx * dx + dy * dy);
    return distance < (ar + br);
}

bool isOffScreen(const sf::Vector2f& pos) {
    return pos.x < 0 || pos.x > 1920 || pos.y < 0 || pos.y > 1080;
}

void wrapAroundScreen(sf::Vector2f& position) {
    if (position.x < 0) position.x = 1920;
    else if (position.x > 1920) position.x = 0;

    if (position.y < 0) position.y = 1080;
    else if (position.y > 1080) position.y = 0;
}

int main() {
    using namespace sf;

    srand(12345);

    VideoMode vm(960, 540);
    RenderWindow window(vm, "Asteroids Enhanced");
    View view(FloatRect(0, 0, 1920, 1080));
    window.setView(view);

    Texture backgroundTexture;
    if (!backgroundTexture.loadFromFile("background.jpg")) return -1;
    Sprite backgroundSprite(backgroundTexture);
    Vector2u texSize = backgroundTexture.getSize();
    backgroundSprite.setScale(1920.f / texSize.x, 1080.f / texSize.y);

    Font font;
    if (!font.loadFromFile("fonts/KOMIKAP_.ttf")) return -1;

    Text scoreText("", font, 30);
    scoreText.setPosition(20, 20);
    Text livesText("", font, 30);
    livesText.setPosition(20, 60);
    Text gameOverText("GAME OVER\nPress Enter to Restart", font, 60);
    gameOverText.setFillColor(Color::Red);
    gameOverText.setPosition(650, 500);

    int score = 0;
    int lives = 3;
    bool gameOver = false;
    float bulletSpeed = 5000.f;

    Texture shipTexture;
    if (!shipTexture.loadFromFile("spaceship.png")) {
        return -1;
    }
    Sprite shipSprite(shipTexture);
    Vector2u shipTexSize = shipTexture.getSize();
    shipSprite.setOrigin(shipTexSize.x / 2.f, shipTexSize.y / 2.f);
    shipSprite.setPosition(960, 540);

    float shipAngle = 0;
    Vector2f shipVelocity(0, 0);

    CircleShape bulletShapes[MAX_BULLETS];
    Vector2f bulletPositions[MAX_BULLETS];
    Vector2f bulletVelocities[MAX_BULLETS];
    bool bulletActive[MAX_BULLETS];
    for (int i = 0; i < MAX_BULLETS; ++i)
        bulletActive[i] = false;

    CircleShape asteroidShapes[MAX_ASTEROIDS];
    Vector2f asteroidVelocities[MAX_ASTEROIDS];
    bool asteroidActive[MAX_ASTEROIDS];

    for (int i = 0; i < MAX_ASTEROIDS; ++i) {
        asteroidShapes[i].setRadius(40);
        asteroidShapes[i].setOrigin(40, 40);
        asteroidShapes[i].setFillColor(Color::White);
        asteroidShapes[i].setPosition(rand() % 1920, -(rand() % 300));
        asteroidVelocities[i] = Vector2f(0, 200 + rand() % 100);
        asteroidActive[i] = true;
    }

    CircleShape explosionShapes[MAX_EXPLOSIONS];
    float explosionTimers[MAX_EXPLOSIONS];
    bool explosionActive[MAX_EXPLOSIONS];
    for (int i = 0; i < MAX_EXPLOSIONS; ++i)
        explosionActive[i] = false;

    Clock clock;
    float fireCooldown = 0;

    SoundBuffer blastbuffer;
    blastbuffer.loadFromFile("blast.wav");
    Sound blast;
    blast.setBuffer(blastbuffer);

    while (window.isOpen()) {
        float dt = clock.restart().asSeconds();
        fireCooldown -= dt;

        Event event;
        while (window.pollEvent(event)) {
            if (event.type == Event::Closed) window.close();
            if (Keyboard::isKeyPressed(Keyboard::Escape)) window.close();
            if (event.type == Event::KeyPressed && event.key.code == Keyboard::Enter) {
                if (gameOver) {
                    gameOver = false;
                    score = 0;
                    lives = 3;
                    shipSprite.setPosition(960, 540);
                    shipAngle = 0;
                    for (int i = 0; i < MAX_ASTEROIDS; ++i) {
                        asteroidShapes[i].setPosition(rand() % 1920, -(rand() % 300));
                        asteroidActive[i] = true;
                    }
                    for (int i = 0; i < MAX_BULLETS; ++i) bulletActive[i] = false;
                    for (int i = 0; i < MAX_EXPLOSIONS; ++i) explosionActive[i] = false;
                }
            }
        }

        if (!gameOver) {
            if (Keyboard::isKeyPressed(Keyboard::Left)) shipAngle -= 360 * dt;
            if (Keyboard::isKeyPressed(Keyboard::Right)) shipAngle += 360 * dt;

            shipVelocity = Vector2f(0, 0);
            if (Keyboard::isKeyPressed(Keyboard::W)) {
                shipVelocity.x += std::cos(degToRad(shipAngle)) * 400.f;
                shipVelocity.y += std::sin(degToRad(shipAngle)) * 400.f;
            }
            if (Keyboard::isKeyPressed(Keyboard::S)) {
                shipVelocity.x -= std::cos(degToRad(shipAngle)) * 400.f;
                shipVelocity.y -= std::sin(degToRad(shipAngle)) * 400.f;
            }
            if (Keyboard::isKeyPressed(Keyboard::A)) shipVelocity.x -= 400.f;
            if (Keyboard::isKeyPressed(Keyboard::D)) shipVelocity.x += 400.f;

            shipSprite.move(shipVelocity * dt);
            shipSprite.setRotation(shipAngle);

            Vector2f shipPos = shipSprite.getPosition();
            wrapAroundScreen(shipPos);
            shipSprite.setPosition(shipPos);

            if (Keyboard::isKeyPressed(Keyboard::Space) && fireCooldown <= 0) {
                for (int i = 0; i < MAX_BULLETS; ++i) {
                    if (!bulletActive[i]) {
                        bulletShapes[i].setRadius(3);
                        bulletShapes[i].setOrigin(3, 3);
                        bulletShapes[i].setFillColor(Color::Red);

                        float angleRad = degToRad(shipAngle - 90);
                        float shipRadius = shipTexSize.y / 2.f;

                        bulletPositions[i] = shipSprite.getPosition() + Vector2f(std::cos(angleRad) * shipRadius, std::sin(angleRad) * shipRadius);
                        bulletVelocities[i] = Vector2f(std::cos(angleRad) * bulletSpeed, std::sin(angleRad) * bulletSpeed);

                        bulletShapes[i].setPosition(bulletPositions[i]);
                        bulletActive[i] = true;
                        fireCooldown = 0.3f;

                        break;
                    }
                }
            }

            for (int i = 0; i < MAX_BULLETS; ++i) {
                if (bulletActive[i]) {
                    bulletPositions[i] += bulletVelocities[i] * dt;
                    bulletShapes[i].setPosition(bulletPositions[i]);
                    if (isOffScreen(bulletPositions[i])) bulletActive[i] = false;
                }
            }

            for (int i = 0; i < MAX_ASTEROIDS; ++i) {
                if (asteroidActive[i]) {
                    Vector2f pos = asteroidShapes[i].getPosition();
                    pos += asteroidVelocities[i] * dt;
                    if (pos.y > 1080) {
                        pos.y = -30;
                        pos.x = rand() % 1920;
                        score -= 5;
                    }
                    asteroidShapes[i].setPosition(pos);
                }
            }

            for (int i = 0; i < MAX_BULLETS; ++i) {
                if (!bulletActive[i]) continue;
                for (int j = 0; j < MAX_ASTEROIDS; ++j) {
                    if (!asteroidActive[j]) continue;
                    if (isColliding(bulletShapes[i].getPosition(), 3, asteroidShapes[j].getPosition(), 40)) {
                        bulletActive[i] = false;
                        asteroidActive[j] = false;
                        score += 10;
                        blast.play();
                        asteroidShapes[j].setPosition(rand() % 1920, -30);
                        asteroidActive[j] = true;
                        for (int e = 0; e < MAX_EXPLOSIONS; ++e) {
                            if (!explosionActive[e]) {
                                explosionShapes[e].setRadius(20);
                                explosionShapes[e].setOrigin(20, 20);
                                explosionShapes[e].setFillColor(Color::Red);
                                explosionShapes[e].setPosition(asteroidShapes[j].getPosition());
                                explosionTimers[e] = 0.3f;
                                explosionActive[e] = true;
                                break;
                            }
                        }
                        break;
                    }
                }
            }

            for (int j = 0; j < MAX_ASTEROIDS; ++j) {
                if (!asteroidActive[j]) continue;
                if (isColliding(shipSprite.getPosition(), shipTexSize.x / 2.f, asteroidShapes[j].getPosition(), 40)) {
                    lives--;
                    if (lives <= 0) {
                        lives = 0;
                        gameOver = true;
                    }
                    asteroidActive[j] = false;
                    asteroidShapes[j].setPosition(rand() % 1920, -30);
                    asteroidActive[j] = true;
                    blast.play();
                }
            }

            if (score < 0) {
                gameOver = true;
                gameOverText.setString("Score less than 0 \nPress Enter to restart");
            }
            else{
            	gameOverText.setString("GAME OVER\nPress Enter to Restart");
            }
        }

        for (int i = 0; i < MAX_EXPLOSIONS; ++i) {
            if (explosionActive[i]) {
                explosionTimers[i] -= dt;
                float alpha = explosionTimers[i] / 0.3f;
                if (alpha < 0) alpha = 0;
                Color c = explosionShapes[i].getFillColor();
                c.a = (sf::Uint8)(255 * alpha);
                explosionShapes[i].setFillColor(c);
                if (explosionTimers[i] <= 0) explosionActive[i] = false;
            }
        }

        if (!gameOver) scoreText.setString("Score: " + std::to_string(score));
        livesText.setString("Lives: " + std::to_string(lives));

        window.clear();
        window.draw(backgroundSprite);
        if (!gameOver) window.draw(shipSprite);
        for (int i = 0; i < MAX_BULLETS; ++i) if (bulletActive[i]) window.draw(bulletShapes[i]);
        for (int i = 0; i < MAX_ASTEROIDS; ++i) if (asteroidActive[i]) window.draw(asteroidShapes[i]);
        for (int i = 0; i < MAX_EXPLOSIONS; ++i) if (explosionActive[i]) window.draw(explosionShapes[i]);
        window.draw(scoreText);
        window.draw(livesText);
        if (gameOver) window.draw(gameOverText);
        window.display();
    }

    return 0;
}

