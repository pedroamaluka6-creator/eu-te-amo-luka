/*
    EU TE AMO INTENSAMENTE
    Jogo de ação medieval 2D — C / raylib

    FASE 1: Sonic
    FASE 2: Sukuna
    FASE 3: A Insegurança
    FINAL: Pedro resgata o príncipe Luka.

    DEPENDÊNCIA:
        raylib: https://www.raylib.com/

    COMPILAR NO PC:
        gcc jogo.c -o jogo -lraylib -lm

    CONTROLES:
        A / D ou setas: movimentar
        ESPAÇO: pular
        J: atacar com espada
        K: esquivar
        ENTER: iniciar / continuar

    O código usa desenhos provisórios para os personagens.
    Para reproduzir exatamente as aparências das referências,
    substitua os desenhos pelas imagens/texturas correspondentes.
*/

#include "raylib.h"
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#define SW 960
#define SH 540
#define GROUND 430
#define MAX_PARTICLES 100

typedef enum {
    MENU,
    PLAYING,
    ENDING,
    GAME_OVER
} GameState;

typedef struct {
    Vector2 pos;
    Vector2 vel;
    float life;
    Color color;
    float size;
} Particle;

typedef struct {
    Rectangle body;
    Vector2 velocity;
    int direction;
    float health;
    float maxHealth;
    float attackTimer;
    float dodgeTimer;
    float invincibleTimer;
    float attackCooldown;
    bool grounded;
    bool attacking;
    bool dodging;
} Player;

typedef struct {
    Rectangle body;
    Vector2 velocity;
    float health;
    float maxHealth;
    float timer;
    float attackTimer;
    float hitFlash;
    int phase;
    int type;
    int direction;
    bool active;
} Boss;

static GameState gameState = MENU;
static Player player;
static Boss boss;
static Particle particles[MAX_PARTICLES];

static int currentStage = 0;
static float worldTime = 0;
static float screenShake = 0;
static float endingTimer = 0;
static float messageTimer = 0;
static char message[128] = "";

static const char *stageNames[3] = {
    "FASE 1 - O DESAFIO DO VELOCISTA",
    "FASE 2 - O REI DAS MALDICOES",
    "FASE 3 - A INSEGURANCA"
};

static Color stageColors[3] = {
    {35, 120, 210, 255},
    {125, 25, 45, 255},
    {45, 30, 75, 255}
};

static float ClampF(float v, float min, float max) {
    if (v < min) return min;
    if (v > max) return max;
    return v;
}

static void ShowMessage(const char *text, float duration) {
    snprintf(message, sizeof(message), "%s", text);
    messageTimer = duration;
}

static void SpawnParticles(Vector2 position, Color color, int amount) {
    for (int i = 0; i < amount; i++) {
        for (int j = 0; j < MAX_PARTICLES; j++) {
            if (particles[j].life <= 0) {
                float angle = ((float)GetRandomValue(0, 360)) * DEG2RAD;
                float speed = (float)GetRandomValue(80, 300);

                particles[j].pos = position;
                particles[j].vel = (Vector2){
                    cosf(angle) * speed,
                    sinf(angle) * speed
                };
                particles[j].life = (float)GetRandomValue(25, 70) / 100.0f;
                particles[j].color = color;
                particles[j].size = (float)GetRandomValue(3, 8);
                break;
            }
        }
    }
}

static void UpdateParticles(float dt) {
    for (int i = 0; i < MAX_PARTICLES; i++) {
        if (particles[i].life > 0) {
            particles[i].life -= dt;
            particles[i].pos.x += particles[i].vel.x * dt;
            particles[i].pos.y += particles[i].vel.y * dt;
            particles[i].vel.y += 300 * dt;
        }
    }
}

static void DrawParticles(void) {
    for (int i = 0; i < MAX_PARTICLES; i++) {
        if (particles[i].life > 0) {
            DrawCircleV(
                particles[i].pos,
                particles[i].size * particles[i].life,
                Fade(particles[i].color, particles[i].life)
            );
        }
    }
}

static void ResetPlayer(void) {
    player.body = (Rectangle){120, GROUND - 82, 42, 82};
    player.velocity = (Vector2){0, 0};
    player.direction = 1;
    player.health = 100;
    player.maxHealth = 100;
    player.attackTimer = 0;
    player.dodgeTimer = 0;
    player.invincibleTimer = 0;
    player.attackCooldown = 0;
    player.grounded = true;
    player.attacking = false;
    player.dodging = false;
}

static void SetupBoss(int stage) {
    boss.body = (Rectangle){690, GROUND - 100, 65, 100};
    boss.velocity = (Vector2){0, 0};
    boss.maxHealth = stage == 2 ? 180 : 150;
    boss.health = boss.maxHealth;
    boss.timer = 0;
    boss.attackTimer = 1.5f;
    boss.hitFlash = 0;
    boss.phase = 0;
    boss.type = stage;
    boss.direction = -1;
    boss.active = true;
}

static void StartGame(void) {
    currentStage = 0;
    worldTime = 0;
    endingTimer = 0;
    memset(particles, 0, sizeof(particles));
    ResetPlayer();
    SetupBoss(currentStage);
    gameState = PLAYING;
    ShowMessage("Pedro: Luka, estou chegando!", 3.0f);
}

static void NextStage(void) {
    currentStage++;

    if (currentStage >= 3) {
        gameState = ENDING;
        endingTimer = 0;
        ShowMessage("O reino finalmente esta em paz...", 4);
        return;
    }

    ResetPlayer();
    SetupBoss(currentStage);

    if (currentStage == 1)
        ShowMessage("O proximo inimigo e Sukuna!", 3);
    else
        ShowMessage("A Inseguranca revelou sua verdadeira forma!", 3);
}

static Rectangle PlayerAttackArea(void) {
    float x = player.direction > 0
        ? player.body.x + player.body.width
        : player.body.x - 75;

    return (Rectangle){
        x,
        player.body.y + 15,
        75,
        55
    };
}

static void DamagePlayer(float damage) {
    if (player.invincibleTimer > 0 || player.dodging)
        return;

    player.health -= damage;
    player.invincibleTimer = 0.85f;
    screenShake = 10;

    SpawnParticles(
        (Vector2){player.body.x + 20, player.body.y + 40},
        RED,
        12
    );

    if (player.health <= 0) {
        player.health = 0;
        gameState = GAME_OVER;
    }
}

static void DamageBoss(float damage) {
    if (!boss.active)
        return;

    boss.health -= damage;
    boss.hitFlash = 0.15f;
    screenShake = 5;

    SpawnParticles(
        (Vector2){boss.body.x + 30, boss.body.y + 45},
        GOLD,
        10
    );

    if (boss.health <= 0) {
        boss.health = 0;
        boss.active = false;
        SpawnParticles(
            (Vector2){boss.body.x + 30, boss.body.y + 40},
            GOLD,
            45
        );

        if (currentStage == 0)
            ShowMessage("Sonic foi derrotado! A jornada continua!", 3);
        else if (currentStage == 1)
            ShowMessage("Sukuna foi derrotado! Resta apenas um inimigo!", 3);
        else
            ShowMessage("Pedro venceu a Inseguranca!", 4);
    }
}

static void UpdatePlayer(float dt) {
    bool left = IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT);
    bool right = IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT);

    bool jump = IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_UP);
    bool attack = IsKeyPressed(KEY_J) || IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    bool dodge = IsKeyPressed(KEY_K) || IsKeyPressed(KEY_LEFT_SHIFT);

    if (player.invincibleTimer > 0)
        player.invincibleTimer -= dt;

    if (player.attackCooldown > 0)
        player.attackCooldown -= dt;

    if (player.attackTimer > 0)
        player.attackTimer -= dt;
    else
        player.attacking = false;

    if (player.dodgeTimer > 0) {
        player.dodgeTimer -= dt;
        player.dodging = true;
        player.velocity.x = player.direction * 650;
    } else {
        player.dodging = false;

        float speed = 260;

        if (left) {
            player.velocity.x = -speed;
            player.direction = -1;
        } else if (right) {
            player.velocity.x = speed;
            player.direction = 1;
        } else {
            player.velocity.x *= 0.75f;
        }

        if (jump && player.grounded) {
            player.velocity.y = -520;
            player.grounded = false;
            SpawnParticles(
                (Vector2){player.body.x + 20, GROUND},
                LIGHTGRAY,
                7
            );
        }

        if (dodge) {
            player.dodgeTimer = 0.23f;
            player.invincibleTimer = 0.35f;
            player.dodging = true;
            SpawnParticles(
                (Vector2){player.body.x + 20, player.body.y + 45},
                SKYBLUE,
                8
            );
        }
    }

    if (attack && player.attackCooldown <= 0) {
        player.attacking = true;
        player.attackTimer = 0.20f;
        player.attackCooldown = 0.38f;
        SpawnParticles(
            (Vector2){
                player.body.x + (player.direction > 0 ? 55 : -10),
                player.body.y + 35
            },
            GOLD,
            5
        );
    }

    player.velocity.y += 1250 * dt;

    player.body.x += player.velocity.x * dt;
    player.body.y += player.velocity.y * dt;

    player.body.x = ClampF(player.body.x, 20, SW - player.body.width - 20);

    if (player.body.y + player.body.height >= GROUND) {
        player.body.y = GROUND - player.body.height;
        player.velocity.y = 0;
        player.grounded = true;
    }

    if (player.attacking && CheckCollisionRecs(
        PlayerAttackArea(), boss.body
    )) {
        static float hitCooldown = 0;

        hitCooldown -= dt;

        if (hitCooldown <= 0) {
            DamageBoss(12);
            hitCooldown = 0.22f;
        }
    }
}

static void BossAttack(void) {
    if (boss.type == 0) {
        /* Sonic: investida veloz */
        boss.velocity.x = boss.direction * 560;
        boss.attackTimer = 1.35f;
        boss.phase = 1;
    }
    else if (boss.type == 1) {
        /* Sukuna: golpe de energia a distancia */
        boss.attackTimer = 1.7f;
        boss.phase = 2;
        screenShake = 7;
    }
    else {
        /* Inseguranca: onda sombria */
        boss.attackTimer = 1.8f;
        boss.phase = 3;
        screenShake = 9;
    }
}

static void UpdateBoss(float dt) {
    if (!boss.active)
        return;

    boss.timer += dt;

    if (boss.hitFlash > 0)
        boss.hitFlash -= dt;

    float playerCenter = player.body.x + player.body.width / 2;
    float bossCenter = boss.body.x + boss.body.width / 2;

    boss.direction = playerCenter < bossCenter ? -1 : 1;

    if (boss.attackTimer > 0)
        boss.attackTimer -= dt;

    if (boss.type == 0) {
        /* SONIC: muito rapido, com pausas para o jogador atacar. */
        if (boss.phase == 1) {
            boss.body.x += boss.velocity.x * dt;

            if (boss.body.x < 30 || boss.body.x > SW - 100) {
                boss.phase = 0;
                boss.velocity.x = 0;
            }

            if (CheckCollisionRecs(boss.body, player.body))
                DamagePlayer(14);
        } else {
            float target = player.body.x + (boss.direction < 0 ? 130 : -130);
            boss.body.x += (target - boss.body.x) * dt * 1.5f;

            if (boss.attackTimer <= 0)
                BossAttack();
        }
    }
    else if (boss.type == 1) {
        /* SUKUNA: avanca, recua e dispara cortes de energia. */
        boss.body.x += (boss.direction * 95) * dt;

        if (boss.phase == 2) {
            if (boss.attackTimer < 1.15f &&
                boss.attackTimer > 0.85f) {
                Rectangle slash = {
                    boss.body.x + (boss.direction < 0 ? -220 : 60),
                    boss.body.y + 20,
                    220,
                    60
                };

                if (CheckCollisionRecs(slash, player.body))
                    DamagePlayer(17);
            }

            if (boss.attackTimer <= 0)
                boss.phase = 0;
        } else if (boss.attackTimer <= 0) {
            BossAttack();
        }

        if (CheckCollisionRecs(boss.body, player.body))
            DamagePlayer(12);
    }
    else {
        /* A INSEGURANCA: teleporte, sombra e ondas de energia. */
        if (boss.phase == 3) {
            if (boss.attackTimer < 1.2f &&
                boss.attackTimer > 0.85f) {
                Rectangle wave = {
                    boss.body.x - 250,
                    GROUND - 38,
                    560,
                    38
                };

                if (CheckCollisionRecs(wave, player.body))
                    DamagePlayer(16);
            }

            if (boss.attackTimer <= 0)
                boss.phase = 0;
        } else {
            float desired = player.body.x + (boss.direction < 0 ? 170 : -170);
            boss.body.x += (desired - boss.body.x) * dt * 0.9f;

            if (boss.attackTimer <= 0)
                BossAttack();
        }

        if (CheckCollisionRecs(boss.body, player.body))
            DamagePlayer(13);
    }

    boss.body.x = ClampF(boss.body.x, 20, SW - boss.body.width - 20);
}

static void DrawBackground(void) {
    Color sky = stageColors[currentStage];

    DrawRectangleGradientV(0, 0, SW, SH, sky, (Color){15, 12, 30, 255});

    for (int i = 0; i < 18; i++) {
        int x = (i * 73 + 30) % SW;
        int y = (i * 37 + 20) % 230;

        DrawCircle(x, y, 2, Fade(RAYWHITE, 0.45f));
    }

    /* Montanhas ao fundo */
    for (int i = 0; i < 8; i++) {
        int x = i * 145 - 50;

        DrawTriangle(
            (Vector2){x, GROUND},
            (Vector2){x + 90, 190 + (i % 3) * 25},
            (Vector2){x + 180, GROUND},
            Fade(BLACK, 0.25f)
        );
    }

    DrawRectangle(0, GROUND, SW, SH - GROUND, (Color){38, 34, 45, 255});
    DrawRectangle(0, GROUND, SW, 8, (Color){185, 155, 100, 255});

    /* Pedras do caminho */
    for (int i = 0; i < 20; i++) {
        DrawRectangle(
            i * 53,
            GROUND + 30 + (i % 2) * 8,
            42,
            4,
            Fade(LIGHTGRAY, 0.2f)
        );
    }

    if (currentStage == 1) {
        DrawCircle(800, 100, 60, Fade(RED, 0.2f));
    }

    if (currentStage == 2) {
        DrawCircle(480, 120, 100, Fade(PURPLE, 0.18f));
    }
}

static void DrawPedro(void) {
    float x = player.body.x;
    float y = player.body.y;

    Color armor = (Color){95, 115, 135, 255};
    Color skin = (Color){230, 185, 150, 255};

    if (player.invincibleTimer > 0 &&
        ((int)(worldTime * 18) % 2 == 0))
        return;

    if (player.dodging)
        armor = SKYBLUE;

    /* Pernas */
    DrawRectangle(x + 7, y + 58, 12, 24, DARKGRAY);
    DrawRectangle(x + 25, y + 58, 12, 24, DARKGRAY);

    /* Corpo e armadura */
    DrawRectangleRounded(
        (Rectangle){x + 3, y + 27, 37, 39},
        0.2f,
        6,
        armor
    );

    DrawRectangle(x + 8, y + 44, 27, 5, GOLD);

    /* Cabeça */
    DrawCircle(x + 21, y + 16, 15, skin);

    /* Cabelo */
    DrawCircle(x + 13, y + 7, 8, (Color){55, 35, 25, 255});
    DrawCircle(x + 24, y + 5, 8, (Color){55, 35, 25, 255});

    /* Olhos */
    DrawCircle(x + 16, y + 16, 2, BLACK);
    DrawCircle(x + 27, y + 16, 2, BLACK);

    /* Espada */
    float swordX = x + (player.direction > 0 ? 39 : -25);
    float swordY = y + 38;

    if (player.attacking) {
        Rectangle sword = {
            player.direction > 0 ? x + 38 : x - 65,
            y + 24,
            85,
            8
        };

        DrawRectanglePro(
            sword,
            (Vector2){0, 4},
            player.direction > 0 ? -35 : 35,
            GOLD
        );

        DrawCircle(
            (int)(x + (player.direction > 0 ? 65 : -25)),
            (int)(y + 20),
            25,
            Fade(SKYBLUE, 0.25f)
        );
    } else {
        DrawRectangle(swordX, swordY, 26, 5, LIGHTGRAY);
        DrawRectangle(swordX + 5, swordY - 5, 5, 15, GOLD);
    }
}

static void DrawSonicBoss(void) {
    float x = boss.body.x;
    float y = boss.body.y;

    Color blue = boss.hitFlash > 0 ? WHITE : (Color){25, 100, 240, 255};

    DrawCircle(x + 32, y + 25, 30, blue);

    /* Espinhos estilizados */
    for (int i = 0; i < 5; i++) {
        DrawTriangle(
            (Vector2){x + 10 + i * 12, y + 15},
            (Vector2){x - 12 + i * 15, y - 20 + i * 3},
            (Vector2){x + 20 + i * 10, y + 35},
            blue
        );
    }

    DrawCircle(x + 43, y + 23, 7, WHITE);
    DrawCircle(x + 46, y + 24, 3, BLACK);
    DrawRectangle(x + 12, y + 70, 17, 25, RED);
    DrawRectangle(x + 39, y + 70, 17, 25, RED);

    if (boss.phase == 1) {
        DrawCircle(x + 30, y + 45, 55, Fade(SKYBLUE, 0.22f));
    }
}

static void DrawSukunaBoss(void) {
    float x = boss.body.x;
    float y = boss.body.y;

    Color robe = boss.hitFlash > 0 ? WHITE : (Color){110, 25, 45, 255};

    DrawRectangleRounded((Rectangle){x + 5, y + 40, 55, 60}, 0.2f, 6, robe);
    DrawCircle(x + 32, y + 22, 24, (Color){230, 185, 150, 255});

    /* Cabelo */
    DrawCircle(x + 20, y + 8, 11, (Color){220, 220, 220, 255});
    DrawCircle(x + 35, y + 5, 12, (Color){220, 220, 220, 255});
    DrawCircle(x + 47, y + 12, 9, (Color){220, 220, 220, 255});

    /* Marcas */
    DrawLineEx((Vector2){x + 18, y + 20}, (Vector2){x + 27, y + 25}, 3, RED);
    DrawLineEx((Vector2){x + 39, y + 20}, (Vector2){x + 48, y + 25}, 3, RED);

    DrawCircle(x + 24, y + 22, 2, BLACK);
    DrawCircle(x + 41, y + 22, 2, BLACK);

    if (boss.phase == 2) {
        DrawLineEx(
            (Vector2){x + 32, y + 50},
            (Vector2){x + (boss.direction < 0 ? -190 : 230), y + 50},
            12,
            Fade(RED, 0.65f)
        );
    }
}

static void DrawInsecurityBoss(void) {
    float x = boss.body.x;
    float y = boss.body.y;

    Color shadow = boss.hitFlash > 0 ? WHITE : (Color){30, 20, 55, 255};

    DrawEllipse(x + 33, y + 45, 38, 55, shadow);
    DrawCircle(x + 32, y + 22, 29, shadow);

    /* Olhos brilhantes */
    DrawCircle(x + 22, y + 20, 5, PURPLE);
    DrawCircle(x + 43, y + 20, 5, PURPLE);

    DrawLineEx(
        (Vector2){x + 23, y + 35},
        (Vector2){x + 42, y + 35},
        3,
        (Color){150, 70, 220, 255}
    );

    /* Tentáculos */
    for (int i = 0; i < 4; i++) {
        float offset = sinf(worldTime * 5 + i) * 12;

        DrawLineEx(
            (Vector2){x + 10 + i * 14, y + 70},
            (Vector2){x - 15 + i * 23 + offset, y + 112},
            8,
            shadow
        );
    }

    if (boss.phase == 3) {
        DrawCircle(
            x + 30,
            y + 80,
            65,
            Fade(PURPLE, 0.18f)
        );
    }
}

static void DrawBoss(void) {
    if (!boss.active)
        return;

    if (boss.type == 0)
        DrawSonicBoss();
    else if (boss.type == 1)
        DrawSukunaBoss();
    else
        DrawInsecurityBoss();
}

static void DrawHealthBar(float x, float y, float width,
                          float health, float maxHealth,
                          const char *label, Color color) {
    DrawText(label, (int)x, (int)y - 23, 18, RAYWHITE);
    DrawRectangle((int)x, (int)y, (int)width, 17, DARKGRAY);

    float amount = ClampF(health / maxHealth, 0, 1);

    DrawRectangle(
        (int)x + 2,
        (int)y + 2,
        (int)((width - 4) * amount),
        13,
        color
    );

    DrawRectangleLines((int)x, (int)y, (int)width, 17, WHITE);
}

static void DrawTouchButton(int x, int y, const char *label) {
    DrawCircle(x, y, 30, Fade(WHITE, 0.18f));
    DrawCircleLines(x, y, 30, Fade(WHITE, 0.8f));
    DrawText(label, x - 12, y - 12, 24, WHITE);
}

static bool TouchButtonPressed(int x, int y, float radius) {
    if (GetTouchPointCount() <= 0)
        return false;

    Vector2 touch = GetTouchPosition();

    return CheckCollisionPointCircle(
        touch,
        (Vector2){x, y},
        radius
    );
}

static void DrawMobileControls(void) {
    DrawTouchButton(65, 475, "<");
    DrawTouchButton(145, 475, ">");
    DrawTouchButton(770, 475, "J");
    DrawTouchButton(850, 475, "K");
    DrawTouchButton(920, 400, "^");
}

static void UpdateMobileControls(void) {
    if (TouchButtonPressed(65, 475, 35)) {
        player.velocity.x = -260;
        player.direction = -1;
    }

    if (TouchButtonPressed(145, 475, 35)) {
        player.v
