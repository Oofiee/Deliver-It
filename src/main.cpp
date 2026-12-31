#include <algorithm>
#include <string>
#include "gfx.h"
#include "input.h"
#include "level.h"
#include "player.h"
#include "scenery.h"
#include <ctime>
#include "audio.h"
static Audio audio;

enum State
{
    TITLE,
    PLAY,
    PAUSED,
    RESULT,
    WIN,
    LOSE
};
struct Game
{
    State state = TITLE;
    int levelNo = 0, falls = 0, money = 0, startFalls = 0, startMoney = 0;
    Level L;
    Player pl;
    Vec3 checkpoint{0, 0, -2};
    float timeLeft = 0, t = 0, yaw = 0, pitch = 0.45f, msgTime = 0;
    std::string msg;
    bool overlay = false, cap30 = false, hitbox = false, lit = true;

    void say(const std::string &s)
    {
        msg = s;
        msgTime = 2.5f;
    }
    void load(int n)
    {
        levelNo = n;
        startMoney = money;
        startFalls = falls;
        L = makeLevel(n);
        pl = Player();
        checkpoint = pl.pos;
        timeLeft = L.timeLimit;
        yaw = 0;
        say(L.name);
    }
    void restart()
    {
        money = startMoney;
        falls = startFalls;
        load(levelNo);
        state = PLAY;
    }
    void respawn()
    {
        audio.play(S_DIE);
        for (int i : pl.stack)
        {
            L.packs[i].state = 0;
            L.packs[i].pos = L.packs[i].home;
        }
        pl = Player();
        pl.pos = checkpoint;
        falls++;
        timeLeft -= 5;
        say("Respawned: -5 s, packages back where last dropped");
    }
    bool carrying(int shape)
    {
        for (int i : pl.stack)
            if (L.packs[i].shape == shape)
                return true;
        return false;
    }
    void grab()
    {
        if (pl.stack.size() >= 2)
        {
            say("Hands full (max 2)");
            return;
        }
        for (int i = 0; i < (int)L.packs.size(); i++)
        {
            Package &p = L.packs[i];
            if (p.state == 0 && flatDist(p.pos, pl.pos) < 1.5f && std::fabs(p.pos.y - pl.pos.y) < 1)
            {
                p.state = 1;
                pl.stack.push_back(i);
                audio.play(S_GRAB);
                return;
            }
        }
    }
    void drop()
    { // deliver at the matching house, otherwise leave it on the floor
        if (pl.stack.empty() || pl.ground < 0)
            return;
        Package &p = L.packs[pl.stack.back()];
        for (auto &h : L.houses)
            if (flatDist(h.pos, pl.pos) < 2.5f && h.shape == p.shape && h.got < h.need)
            {
                h.got++;
                p.state = 2;
                money += 100;
                pl.stack.pop_back();
                say("Delivered! +$100");
                audio.play(S_DELIVER);
                return;
            }
        Kind k = L.plats[pl.ground].kind;
        if (k == MOVING || k == BRITTLE)
        {
            say("Too unstable to drop here");
            return;
        }
        // home = last drop position: the package returns here if you die holding it
        p.state = 0;
        p.pos = p.home = pl.pos;
        pl.stack.pop_back();
        say("Package dropped");
        audio.play(S_DROP);
    }
    // falling hazard: random platform, spot and delay each time
    void placeRock(Rock &r)
    {
        const int area[4] = {2, 5, 6, 7};
        const Platform &a = L.plats[area[std::rand() % 4]];
        auto spread = [](float half)
        { return (std::rand() % 201 - 100) / 100.0f * half; };
        r.x = a.x + spread(a.w / 2 - .6f);
        r.z = a.z + spread(a.d / 2 - .6f);
        r.floor = a.top;
        r.y = a.top + 10;
        r.timer = -(std::rand() % 200) / 100.0f;
    }
    void step(float dt, const Input &in, bool jump)
    {
        t += dt;
        timeLeft -= dt;
        for (auto &p : L.plats)
            p.update(dt, t);
        for (auto &g : L.gates)
        {
            bool open = g.evaluate(carrying(g.a), carrying(g.b));
            if (open && !g.open)
                audio.play(S_GATE);
            // never close a gate on top of the player
            g.open = open || (g.open && pl.box().hits(g.box()));
        }
        if (jump && pl.ground >= 0)
            audio.play(S_JUMP);
        pl.update(dt, in, yaw, L, jump);
        bool dead = pl.pos.y < -6; // kill zone
        if (pl.ground >= 0)
        {
            Platform &p = L.plats[pl.ground];
            if (p.kind == BRITTLE && p.stood == 0)
                p.stood = 0.001f;
            if (p.kind == CHECKPOINT && checkpoint.z < p.z - 2)
            {
                checkpoint = {0, p.top, p.z - 2};
                say("Checkpoint saved");
                audio.play(S_CHECK);
            }
        }
        // fire: HP drains for as long as you touch a lit platform
        if (pl.ground >= 0 && L.plats[pl.ground].hot)
        {
            pl.hp -= BURN_RATE * dt;
            say("Burning!");
            audio.play(S_BURN);
        }
        pl.safe -= dt;
        for (auto &r : L.rocks)
        {
            if (r.timer > 2.1f)
                placeRock(r);
            r.timer += dt;
            float fall = std::max(0.0f, r.timer - 1); // 1 s warning, then drop
            r.y = r.floor + 10 - 12 * fall * fall;
            if (r.timer > 0 && pl.safe <= 0 && pl.box().hits({{r.x, r.y, r.z}, {.6f, .6f, .6f}}))
            {
                pl.hp -= 35;
                pl.safe = 1;
                say("Hit! -35 HP");
                audio.play(S_HIT);
            }
        }
        if (pl.hp <= 0)
            dead = true;
        if (dead)
            respawn();
        bool done = true;
        for (auto &h : L.houses)
            done = done && h.got == h.need;
        if (done)
        {
            state = RESULT;
            audio.play(S_WIN);
        }
        else if (timeLeft <= 0)
        {
            state = LOSE;
            audio.play(S_LOSE);
        }
    }
};

static void draw(Game &g, Shader &sh, GLuint *tex, int w, int h, float fps)
{
    const float sky[3][4] = {{.05f, .06f, .16f, 1}, {.45f, .65f, .8f, 1}, {.22f, .04f, .03f, 1}};
    const float *s = sky[g.levelNo];
    glViewport(0, 0, w, h);
    glClearColor(s[0], s[1], s[2], 1);
    glFogfv(GL_FOG_COLOR, s);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glEnable(GL_DEPTH_TEST);
    // perspective camera orbiting the player
    double top = 0.1 * std::tan(30 * PI / 180), right = top * w / h;
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glFrustum(-right, right, -top, top, 0.1, 200);
    Vec3 fwd{std::sin(g.yaw), 0, std::cos(g.yaw)};
    Vec3 eye = g.pl.pos + Vec3{0, 1.5f, 0} - fwd * (9 * std::cos(g.pitch)) + Vec3{0, 9 * std::sin(g.pitch), 0};
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glRotatef(g.pitch * 180 / PI, 1, 0, 0);
    glRotatef(180 - g.yaw * 180 / PI, 0, 1, 0);
    glTranslatef(-eye.x, -eye.y, -eye.z);
    const float sun[4] = {0.4f, 1, -0.5f, 0}; // w = 0: directional
    glLightfv(GL_LIGHT0, GL_POSITION, sun);
    sh.use(sh.id);
    sh.set1i(sh.loc(sh.id, "lit"), g.lit);

    glBindTexture(GL_TEXTURE_2D, tex[0]);
    sh.material(0.05f, 8);
    drawScenery(g.levelNo, g.t, sh, g.lit);

    // platforms: metal material
    glBindTexture(GL_TEXTURE_2D, tex[1]);
    sh.material(0.6f, 48);
    for (auto &p : g.L.plats)
    {
        if (p.gone > 0)
            continue;
        const float col[6][3] = {{.55f, .58f, .7f}, {.6f, .4f, .9f}, {.75f, .55f, .35f}, {.6f, .9f, 1}, {.45f, .45f, .45f}, {.35f, .8f, .45f}};
        if (p.hot)
            glColor3f(1, .35f, 0);
        else if (p.stood > 0)
            glColor3f(.9f, .25f, .15f);
        else
            glColor3fv(col[p.kind]);
        Box b = p.box();
        drawBox(b.c, b.h);
    }
    // everything else: matte material
    glBindTexture(GL_TEXTURE_2D, tex[2]);
    sh.material(0.1f, 8);
    for (auto &gt : g.L.gates)
    {
        glColor3f(gt.open ? .2f : .9f, gt.open ? .9f : .2f, .25f);
        for (int side : {-1, 1})
            drawBox({gt.x + side * (gt.w / 2 - .1f), gt.floor + 2, gt.z}, {.1f, 2, .25f});
        drawBox({gt.x, gt.floor + 4, gt.z}, {gt.w / 2, .15f, .25f});
        if (!gt.open) // laser bars
            for (float y = .3f; y < 4; y += .6f)
                drawBox({gt.x, gt.floor + y, gt.z}, {gt.w / 2, .07f, .07f});
        drawShape(gt.a, {gt.x + 1, gt.floor + 4.6f, gt.z}, .3f); // input A (on +x side)
        drawShape(gt.b, {gt.x - 1, gt.floor + 4.6f, gt.z}, .3f); // input B
    }
    glBindTexture(GL_TEXTURE_2D, tex[0]);
    for (auto &gt : g.L.gates)
        drawGateSign(gt.logic, gt.x, gt.floor + 5.8f, gt.z, sh, g.lit);
    // spawn pad at level start, plus the saved checkpoint pad
    for (Vec3 pad : {Vec3{0, 0, -2}, g.checkpoint})
    {
        glColor3f(.1f, .9f, .8f);
        drawBox(pad + Vec3{0, .02f, 0}, {.9f, .02f, .9f});
        glColor3f(.1f, .2f, .3f);
        drawBox(pad + Vec3{0, .04f, 0}, {.6f, .02f, .6f});
    }
    for (auto &ho : g.L.houses)
    {
        glColor3f(.85f, .85f, .9f);
        drawBox(ho.pos + Vec3{0, 1, 1}, {1.2f, 1, .6f});
        glColor3f(.3f, .3f, .4f);
        drawPyramid(ho.pos + Vec3{0, 2.6f, 1}, .7f);
        for (int i = 0; i < ho.need - ho.got; i++)
            drawShape(ho.shape, ho.pos + Vec3{i * .8f - (ho.need - ho.got - 1) * .4f, 3.8f, 1}, .3f);
    }
    for (auto &p : g.L.packs)
        if (p.state == 0)
            drawShape(p.shape, p.pos + Vec3{0, .4f, 0}, .35f);
    for (auto &r : g.L.rocks)
    {
        if (r.y < r.floor - 1)
            continue;
        glColor3f(.5f, .2f, .1f);
        drawSphere({r.x, r.y, r.z}, .6f);
        glColor3f(.1f, 0, 0);
        drawBox({r.x, r.floor + .02f, r.z}, {.6f, .02f, .6f}); // warning
    }
    // courier built from primitives, with the package stack on top
    Vec3 p = g.pl.pos;
    glPushMatrix();
    glTranslatef(p.x, p.y, p.z);
    glRotatef(g.pl.facing * 180 / PI, 0, 1, 0);
    glColor3f(.15f, .2f, .35f);
    drawBox({-.18f, .3f, 0}, {.13f, .3f, .15f});
    drawBox({.18f, .3f, 0}, {.13f, .3f, .15f});
    glColor3f(1, .55f, .1f);
    drawBox({0, .9f, 0}, {.35f, .32f, .22f});
    glColor3f(.9f, .95f, 1);
    drawSphere({0, 1.45f, 0}, .28f);
    glColor3f(.1f, .7f, .9f);
    drawBox({0, 1.47f, .24f}, {.18f, .09f, .06f}); // visor
    glPopMatrix();
    for (int i = 0; i < (int)g.pl.stack.size(); i++)
        drawShape(g.L.packs[g.pl.stack[i]].shape, p + Vec3{0, 2.05f + i * .55f, 0}, .25f);
    sh.use(0);
    glBindTexture(GL_TEXTURE_2D, 0);
    if (g.hitbox)
    { // debug collision boxes
        glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
        glColor3f(0, 1, 0);
        Box b = g.pl.box();
        drawBox(b.c, b.h);
        for (auto &q : g.L.plats)
        {
            Box c = q.box();
            drawBox(c.c, c.h);
        }
        for (auto &q : g.L.gates)
        {
            Box c = q.box();
            drawBox(c.c, c.h);
        }
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    }

    // HUD and menus, in a 960x540 virtual screen
    glDisable(GL_DEPTH_TEST);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, 960, 540, 0, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glColor3f(1, 1, 1);
    char b[256];
    if (g.state == TITLE)
    {
        text(300, 140, 7, "DELIVER IT!");
        text(330, 270, 3, "ENTER - Start\nESC - Exit");
        text(150, 400, 2, "WASD move  Mouse look  SPACE jump  E grab  Q drop / deliver");
        return;
    }
    snprintf(b, sizeof b, "%s\nTime %d   Pay $%d   Falls %d   Carrying %d/2", g.L.name,
             (int)std::max(0.f, g.timeLeft), g.money, g.falls, (int)g.pl.stack.size());
    text(12, 12, 2, b);
    auto bar = [](float y, float frac, float r, float gr, const char *label)
    {
        frac = std::max(0.0f, std::min(1.0f, frac));
        glColor3f(.2f, .2f, .2f);
        glRectf(12, y, 212, y + 16);
        glColor3f(r, gr, .2f);
        glRectf(12, y, 12 + 200 * frac, y + 16);
        glColor3f(1, 1, 1);
        text(220, y, 2, label);
    };
    char v[32];
    snprintf(v, sizeof v, "HP %d", (int)std::max(0.0f, g.pl.hp));
    bar(60, g.pl.hp / 100, .9f, .2f, v);

    for (auto &gt : g.L.gates)
        if (std::fabs(gt.z - p.z) < 6 && std::fabs(gt.x - p.x) < gt.w / 2)
        {
            snprintf(b, sizeof b, "%s gate: A = %s, B = %s (%s)", LOGIC[gt.logic],
                     SHAPE[gt.a], SHAPE[gt.b], gt.open ? "OPEN" : "CLOSED");
            text(260, 120, 2, b);
        }
    if (g.msgTime > 0)
        text(260, 500, 2, g.msg.c_str());
    if (g.overlay)
    {
        snprintf(b, sizeof b, "FPS %.0f\nFrame %.2f ms\nCap30 %s", fps, 1000 / fps, g.cap30 ? "ON" : "OFF");
        text(800, 12, 2, b);
    }
    if (g.state == RESULT || g.state == LOSE)
    {
        int got = 0, need = 0;
        for (auto &ho : g.L.houses)
        {
            got += ho.got;
            need += ho.need;
        }
        float left = std::max(0.0f, g.timeLeft), share = left / g.L.timeLimit;
        const char *rank = g.state == LOSE ? "-" : share > 0.4f ? "A"
                                               : share > 0.2f   ? "B"
                                                                : "C";
        glColor3f(.05f, .05f, .1f);
        glRectf(220, 100, 740, 440);
        glColor3f(1, .85f, .2f);
        text(250, 120, 3, g.state == LOSE ? "TIME RAN OUT" : "LEVEL COMPLETE");
        glColor3f(1, 1, 1);
        snprintf(b, sizeof b, "%s\n\nPackages  %d / %d\nTime used  %d s\nTime left  %d s\n"
                              "Pay this level  $%d\nRespawns  %d\nHP left  %d\nRank  %s",
                 g.L.name, got, need, (int)(g.L.timeLimit - left), (int)left,
                 g.money - g.startMoney, g.falls - g.startFalls, (int)std::max(0.0f, g.pl.hp), rank);
        text(250, 170, 2, b);
        text(250, 400, 2, g.state == LOSE ? "ENTER - Retry level    M - Main menu" : "ENTER - Continue    M - Main menu");
    }
    if (g.state == PAUSED)
        text(300, 200, 3, "PAUSED\nESC - Resume\nM - Main menu");
    if (g.state == PAUSED || g.state == RESULT || g.state == LOSE)
    {
        glColor3f(.9f, .5f, .1f);
        glRectf(380, 455, 580, 495);
        glColor3f(1, 1, 1);
        text(410, 468, 2, "RESTART LEVEL (R)");
    }
    if (g.state == WIN)
        text(220, 200, 3, "EMPLOYEE OF THE MONTH!\nENTER - Main menu");
}

int main()
{
    if (!glfwInit())
        return 1;
    GLFWwindow *win = glfwCreateWindow(1280, 720, "Deliver It!", nullptr, nullptr);
    if (!win)
        return 1;
    glfwMakeContextCurrent(win);
    glfwSwapInterval(1);
    Shader sh;
    sh.init();
    GLuint tex[3];
    makeTextures(tex);
    glEnable(GL_TEXTURE_2D);

    std::srand((unsigned)std::time(nullptr));
    audio.init();
    Game g;
    g.load(0);
    Input in;
    double last = glfwGetTime(), mx = 0, my = 0;
    float fps = 60;
    bool mouseWas = false;
    // Button layout for the GameSir G7 SE on Linux
    glfwUpdateGamepadMappings(
        "03000000373500007310000064060000,GameSir G7 SE,"
        "a:b0,b:b1,x:b2,y:b3,back:b6,start:b7,guide:b8,leftstick:b9,rightstick:b10,"
        "leftshoulder:b4,rightshoulder:b5,dpup:h0.1,dpright:h0.2,dpdown:h0.4,dpleft:h0.8,"
        "leftx:a0,lefty:a1,lefttrigger:a2,rightx:a3,righty:a4,righttrigger:a5,"
        "platform:Linux,");
    while (!glfwWindowShouldClose(win))
    {
        // F2 caps at 30 FPS to prove frame-rate independence
        while (g.cap30 && glfwGetTime() - last < 1.0 / 30)
        {
        }
        double now = glfwGetTime();
        float dt = std::min(float(now - last), 0.1f); // delta time
        last = now;
        fps += (1 / std::max(dt, 0.0001f) - fps) * 0.05f;
        glfwPollEvents();
        in.poll(win);

        double x, y;
        glfwGetCursorPos(win, &x, &y);
        if (g.state == PLAY)
        {
            g.yaw -= float(x - mx) * 0.003f;
            g.yaw -= in.lookX * 2.5f * dt;
            g.pitch += in.lookY * 1.8f * dt;
            g.pitch = std::max(-0.1f, std::min(1.2f, g.pitch + float(y - my) * 0.003f));
        }
        mx = x;
        my = y;

        if (in.pressed[OVERLAY])
            g.overlay = !g.overlay;
        if (in.pressed[CAP])
            g.cap30 = !g.cap30;
        if (in.pressed[HITBOX])
            g.hitbox = !g.hitbox;
        if (in.pressed[LIGHT])
            g.lit = !g.lit;

        // left click, converted to the 960x540 HUD coordinates
        bool down = glfwGetMouseButton(win, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS;
        bool clicked = down && !mouseWas;
        mouseWas = down;
        int ww, wh;
        glfwGetWindowSize(win, &ww, &wh);
        double cx = x * 960 / std::max(ww, 1), cy = y * 540 / std::max(wh, 1);
        bool onButton = clicked && cx >= 380 && cx <= 580 && cy >= 455 && cy <= 495;
        bool canRestart = g.state == PAUSED || g.state == RESULT || g.state == LOSE;

        audio.tune = g.levelNo;
        if (in.pressed[MUTE])
            audio.muted = !audio.muted;
        if ((g.state != PLAY && in.pressed[CONFIRM]) || (canRestart && (onButton || in.pressed[RESTART])))
            audio.play(S_CLICK);

        if (canRestart && (in.pressed[RESTART] || onButton))
            g.restart();
        else if (g.state == TITLE)
        {
            if (in.pressed[CONFIRM])
            {
                g.money = g.falls = 0;
                g.load(0);
                g.state = PLAY;
            }
            if (glfwGetKey(win, GLFW_KEY_ESCAPE) == GLFW_PRESS)
                break;
        }
        else if (g.state == PLAY)
        {
            if (in.pressed[PAUSE])
                g.state = PAUSED;
            else
            {
                if (in.pressed[GRAB])
                    g.grab();
                if (in.pressed[DROP])
                    g.drop();
                g.msgTime -= dt;
                int n = std::max(1, (int)std::ceil(dt * 120)); // substeps for stable collision
                for (int i = 0; i < n && g.state == PLAY; i++)
                    g.step(dt / n, in, in.pressed[JUMP] && i == 0);
            }
        }
        else if (g.state == PAUSED)
        {
            if (in.pressed[PAUSE])
                g.state = PLAY;
            if (in.pressed[MENU])
                g.state = TITLE;
        }
        else if (g.state == RESULT)
        {
            if (in.pressed[MENU])
                g.state = TITLE;
            else if (in.pressed[CONFIRM])
            {
                if (g.levelNo < 2)
                {
                    g.load(g.levelNo + 1);
                    g.state = PLAY;
                }
                else
                    g.state = WIN;
            }
        }
        else
        {
            if (in.pressed[CONFIRM] && g.state == LOSE)
            {
                g.restart();
            }
            else if (in.pressed[CONFIRM] || in.pressed[MENU])
                g.state = TITLE;
        }
        glfwSetInputMode(win, GLFW_CURSOR, g.state == PLAY ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL);
        int w, h;
        glfwGetFramebufferSize(win, &w, &h);
        if (w > 0 && h > 0)
            draw(g, sh, tex, w, h, fps);
        glfwSwapBuffers(win);
    }
    audio.shutdown();
    glfwTerminate();
}
