// Test fuer Skelett, Animator und SkinnedModel-Loader. Braucht ein Fenster + GPU (wie die Examples)
// und assets/skin.glb (tools/make_test_skin_glb.py). Ausgabe: PASS/FAIL je Pruefung, Exit-Code 0 = alles gut.
#include "engine.hpp"
#include <cmath>
#include <cstdio>

static int passed = 0, failed = 0;

static void check(bool ok, const char* what){
    if(ok) passed++; else { failed++; std::printf("FAIL: %s\n", what); }
}
static bool near(float a, float b, float eps = 1e-4f){ return std::fabs(a - b) <= eps; }
static bool nearV(const glm::vec3& a, const glm::vec3& b, float eps = 1e-4f){
    return near(a.x, b.x, eps) && near(a.y, b.y, eps) && near(a.z, b.z, eps);
}
static bool isIdentity(const glm::mat4& m){
    for(int c = 0; c < 4; c++) for(int r = 0; r < 4; r++)
        if(!near(m[c][r], c == r ? 1.0f : 0.0f)) return false;
    return true;
}
// Punkt p (Mesh-Raum, Bind-Pose) mit Bone-Matrix m verschieben
static glm::vec3 apply(const glm::mat4& m, glm::vec3 p){ return glm::vec3(m * glm::vec4(p, 1.0f)); }


// ---- Teil 1: reine Mathe, ohne Datei und GPU ----
static void testMath(){
    Skeleton sk;
    sk.names = {"a", "b"};
    sk.parent = {-1, 0};
    sk.bind = {JointTRS(), JointTRS()};
    sk.bind[1].t = glm::vec3(0, 1, 0);
    sk.inverseBind = {glm::mat4(1.0f), glm::translate(glm::mat4(1.0f), glm::vec3(0, -1, 0))};
    sk.outerWorld = {glm::mat4(1.0f), glm::mat4(1.0f)};
    sk.order = {0, 1};

    std::vector<glm::mat4> out;
    Animator::evaluate(sk, nullptr, 0.0f, out);
    check(out.size() == 2 && isIdentity(out[0]) && isIdentity(out[1]), "Bind-Pose ohne Clip = Einheitsmatrizen");

    // Rotation um Z: Keyframes bei 0 s (0 Grad) und 1 s (180 Grad). In der Mitte muessen es 90 Grad sein (Slerp).
    Clip clip;
    clip.duration = 1.0f;
    Channel c;
    c.joint = 0; c.path = AnimPath::Rotation;
    c.times = {0.0f, 1.0f};
    c.values = {glm::vec4(0, 0, 0, 1), glm::vec4(0, 0, 1, 0)};       // w=1 / Rz(180) = (0,0,1,0)
    clip.channels.push_back(c);

    Animator::evaluate(sk, &clip, 0.5f, out);
    check(nearV(apply(out[0], glm::vec3(1, 0, 0)), glm::vec3(0, 1, 0)), "Slerp Mitte: (1,0,0) wird zu (0,1,0)");
    // Kind (b) haengt am Eltern-Joint: sein Ursprung (0,1,0) dreht sich mit nach (-1,0,0)... Bone = G*IBM, G*(0,0,0) = Eltern * (0,1,0)
    check(nearV(apply(out[1], glm::vec3(0, 1, 0)), glm::vec3(-1, 0, 0)), "Kind folgt der Drehung des Eltern-Joints");

    Animator::evaluate(sk, &clip, -3.0f, out);
    check(isIdentity(out[0]), "vor dem ersten Keyframe: Randwert");
    Animator::evaluate(sk, &clip, 9.0f, out);
    check(nearV(apply(out[0], glm::vec3(1, 0, 0)), glm::vec3(-1, 0, 0)), "nach dem letzten Keyframe: Randwert (180 Grad)");

    // Node ohne Joint zwischen Eltern und Kind: er zaehlt mit und das Kind folgt trotzdem
    Skeleton gap = sk;
    gap.outerWorld[1] = glm::translate(glm::mat4(1.0f), glm::vec3(1, 0, 0));
    Animator::evaluate(gap, &clip, 0.5f, out);
    check(nearV(apply(out[1], glm::vec3(0, 1, 0)), glm::vec3(-1, 1, 0)), "Zwischen-Node: Kind folgt dem Eltern-Joint");

    // Step: springt erst bei der naechsten Zeit
    clip.channels[0].interp = Interp::Step;
    Animator::evaluate(sk, &clip, 0.99f, out);
    check(isIdentity(out[0]), "Step: vor der Zeit noch alter Wert");
    Animator::evaluate(sk, &clip, 1.0f, out);
    check(nearV(apply(out[0], glm::vec3(1, 0, 0)), glm::vec3(-1, 0, 0)), "Step: bei der Zeit neuer Wert");

    // Kaputter Channel (Zeiten und Werte nicht gleich viele) darf nichts zerstoeren
    clip.channels[0].values.pop_back();
    Animator::evaluate(sk, &clip, 0.5f, out);
    check(isIdentity(out[0]), "kaputter Channel wird uebersprungen");

    // Zwei Keyframes mit negativem Quaternion (q und -q sind dieselbe Drehung): Slerp nimmt den kurzen Weg
    clip.channels[0].values = {glm::vec4(0, 0, 0, 1), glm::vec4(0, 0, -std::sin(0.1f), -std::cos(0.1f))};   // -q = Rz(0.2 rad)
    clip.channels[0].interp = Interp::Linear;
    Animator::evaluate(sk, &clip, 0.5f, out);
    check(nearV(apply(out[0], glm::vec3(1, 0, 0)), glm::vec3(std::cos(0.1f), std::sin(0.1f), 0), 1e-3f), "Slerp nimmt den kurzen Weg (q und -q = 0.2 rad, Mitte 0.1 rad)");
}


// ---- Teil 2: Loader mit assets/skin.glb ----
static void testLoader(SDL_GPUDevice* dev, SkinnedModel& model){

    bool loaded = model.load(dev, "assets/skin.glb");
    check(loaded, "skin.glb laden");
    if(!loaded) return;                     // sonst greifen die Pruefungen unten ins Leere
    const AnimData& ad = model.anim();
    const Skeleton& sk = ad.skeleton;

    check(sk.jointCount() == 3, "3 Joints");
    check(sk.names.size() == 3 && sk.names[0] == "spitze" && sk.names[1] == "wurzel" && sk.names[2] == "mitte", "Joint-Namen in Skin-Reihenfolge");
    check(sk.parent[0] == 2 && sk.parent[1] == -1 && sk.parent[2] == 1, "Eltern: spitze->mitte, wurzel->keiner, mitte->wurzel");

    // Eltern muessen in order vor ihren Kindern stehen (die Datei hat das absichtlich vertauscht)
    std::vector<int> pos(3, -1);
    for(size_t i = 0; i < sk.order.size(); i++) pos[sk.order[i]] = (int)i;
    check(sk.order.size() == 3 && pos[1] < pos[2] && pos[2] < pos[0], "order: Eltern vor Kindern");

    check(nearV(glm::vec3(sk.outerWorld[1][3]), glm::vec3(0.5f, 0, 0)), "Node ueber der Wurzel (armature) wird mitgerechnet");
    check(nearV(sk.bind[2].t, glm::vec3(0, 1, 0)) && nearV(sk.bind[0].t, glm::vec3(0, 1, 0)), "Ruhepose Position");
    check(nearV(glm::vec3(sk.inverseBind[0][3]), glm::vec3(-0.5f, -2, 0)), "Inverse-Bind-Matrix der Spitze");

    check(ad.clips.size() == 2, "2 Clips");
    int bend = ad.findClip("bend"), snap = ad.findClip("snap");
    check(bend >= 0 && snap >= 0 && ad.findClip("gibtsnicht") == -1, "Clips nach Namen finden");
    if(bend < 0 || snap < 0) return;
    check(near(ad.clips[bend].duration, 2.0f) && near(ad.clips[snap].duration, 2.0f), "Dauer 2 s");
    check(ad.clips[bend].channels.size() == 4, "bend: 4 Channels (der Channel auf einem Nicht-Joint ist weg)");
    check(ad.clips[snap].channels.size() == 1 && ad.clips[snap].channels[0].interp == Interp::Step, "snap: 1 Channel, Step");

    check(model.mesh() != nullptr && model.texture() != nullptr, "Mesh und Textur vorhanden");

    // ---- Pose: Rechnung von Hand (siehe tools/make_test_skin_glb.py) ----
    std::vector<glm::mat4> b;
    Animator::evaluate(sk, &ad.clips[bend], 0.0f, b);
    check(isIdentity(b[0]) && isIdentity(b[1]) && isIdentity(b[2]), "bend t=0: alles Bind-Pose = Einheitsmatrizen");

    // t = 1: wurzel (1,0,0) verschoben, mitte 90 Grad, spitze 45 Grad und y-Skalierung 1.5
    Animator::evaluate(sk, &ad.clips[bend], 1.0f, b);
    check(nearV(apply(b[1], glm::vec3(0.5f, 0, 0)), glm::vec3(1.5f, 0, 0)), "bend t=1: Wurzel um 1 in x verschoben");
    check(nearV(apply(b[2], glm::vec3(0.5f, 1, 0)), glm::vec3(1.5f, 1, 0)), "bend t=1: Mitte-Joint folgt der Wurzel");
    check(nearV(apply(b[0], glm::vec3(0.5f, 2, 0)), glm::vec3(0.5f, 1, 0)), "bend t=1: Spitze-Joint (90 Grad der Mitte)");
    check(nearV(apply(b[0], glm::vec3(0.5f, 3, 0)), glm::vec3(-0.56066017f, -0.06066017f, 0)), "bend t=1: Punkt ueber der Spitze (45 Grad + Skalierung 1.5)");

    // snap: Step-Rotation der Mitte
    Animator::evaluate(sk, &ad.clips[snap], 0.99f, b);
    check(isIdentity(b[2]), "snap t=0.99: noch nicht gesprungen");
    Animator::evaluate(sk, &ad.clips[snap], 1.0f, b);
    check(nearV(apply(b[0], glm::vec3(0.5f, 2, 0)), glm::vec3(-0.5f, 1, 0)), "snap t=1: gesprungen");
    Animator::evaluate(sk, &ad.clips[snap], 1.5f, b);
    check(nearV(apply(b[0], glm::vec3(0.5f, 2, 0)), glm::vec3(-0.5f, 1, 0)), "snap t=1.5: bleibt");
    Animator::evaluate(sk, &ad.clips[snap], 2.0f, b);
    check(isIdentity(b[2]), "snap t=2: zurueck");

    // ---- Animator ----
    Animator a;
    check(a.bones().empty() && !a.play(0) && !a.play("bend"), "Animator ohne Daten: nichts geht, nichts stuerzt ab");
    a.setData(&ad);
    check(a.bones().size() == 3 && isIdentity(a.bones()[0]) && a.clip() == -1, "setData: Bind-Pose, kein Clip");
    check(!a.play("gibtsnicht") && !a.play(7) && !a.play(-1) && a.clip() == -1, "unbekannter Clip wird abgelehnt");

    check(a.play("bend") && a.clip() == bend && near(a.time(), 0.0f) && a.looping(), "play: Clip, Zeit 0, Loop");
    a.update(0.5f);
    check(near(a.time(), 0.5f), "update(0.5): Zeit 0.5");
    a.update(1.5f);
    check(near(a.time(), 0.0f) && !a.finished(), "Loop: bei der Dauer zurueck auf 0");
    a.update(5.25f);
    check(near(a.time(), 1.25f), "Loop: mehrere Runden auf einmal");
    a.setTime(-0.5f);
    check(near(a.time(), 1.5f), "setTime(-0.5) im Loop = 1.5");
    a.setTime(1.0f);
    std::vector<glm::mat4> ref;
    Animator::evaluate(sk, &ad.clips[bend], 1.0f, ref);
    bool same = a.bones().size() == ref.size();
    for(size_t i = 0; same && i < ref.size(); i++) same = apply(a.bones()[i], glm::vec3(0.5f, 3, 0)) == apply(ref[i], glm::vec3(0.5f, 3, 0));
    check(same, "Animator.bones() = evaluate() fuer dieselbe Zeit");

    check(a.play("bend", false) && !a.looping(), "ohne Loop starten");
    a.update(1.0f);
    check(near(a.time(), 1.0f) && !a.finished(), "ohne Loop: mitten drin nicht fertig");
    a.update(5.0f);
    check(near(a.time(), 2.0f) && a.finished(), "ohne Loop: bleibt am Ende stehen, finished()");
    a.setTime(-3.0f);
    check(near(a.time(), 0.0f), "ohne Loop: setTime unter 0 bleibt bei 0");

    check(a.play("bend", false, -1.0f) && near(a.time(), 2.0f) && !a.finished(), "rueckwaerts ohne Loop: startet am Ende");
    a.update(5.0f);
    check(near(a.time(), 0.0f) && a.finished(), "rueckwaerts ohne Loop: fertig bei 0");

    check(a.play("snap", true, 2.0f), "mit speed 2 starten");
    a.update(0.25f);
    check(near(a.time(), 0.5f) && near(a.speed(), 2.0f), "speed 2: 0.25 s sind 0.5 Clip-Sekunden");

    a.stop();
    check(a.clip() == -1 && isIdentity(a.bones()[0]) && isIdentity(a.bones()[2]), "stop: wieder Bind-Pose");
    check(near(a.duration(), 0.0f), "ohne Clip Dauer 0");
}


// ---- Teil 3: Fehlerfaelle ----
static void testErrors(SDL_GPUDevice* dev){
    SDL_Log("(Die naechsten Fehlermeldungen sind Absicht)");
    SkinnedModel m1;
    check(!m1.load(dev, "assets/figur.glb"), "Modell ohne Skin wird abgelehnt");
    SkinnedModel m2;
    check(!m2.load(dev, "assets/gibtsnicht.glb"), "fehlende Datei wird abgelehnt");
    SkinnedModel m3;
    check(!m3.load(dev, "assets/test.png"), "keine glTF-Datei wird abgelehnt");

    SkinMeshData bad;
    SkinVertex v = {};
    v.joints[0] = MAX_BONES;                     // eine zu grosse Joint-Nummer
    bad.vertices.assign(3, v);
    bad.indices = {0, 1, 2};
    SkinnedMesh sm;
    check(!sm.create(dev, bad), "Joint-Index >= MAX_BONES wird abgelehnt");
    SkinnedMesh sm2;
    check(!sm2.create(dev, SkinMeshData()), "leere Daten werden abgelehnt");
    bad.vertices.assign(3, SkinVertex());
    SkinnedMesh sm3;
    check(sm3.create(dev, bad) && !sm3.create(dev, bad), "gueltig ja, zweiter create-Aufruf nein");
}


int main(int, char**){
    testMath();

    Window window;
    window.setAll("anim_test", 320, 200, 0);
    if(!window.init()) return 2;
    Gpu gpu;
    if(!gpu.start(window.handle())) return 2;

    {
        SkinnedModel model;
        testLoader(gpu.getDevice(), model);
        testErrors(gpu.getDevice());
    }

    std::printf("%d bestanden, %d fehlgeschlagen\n", passed, failed);
    return failed ? 1 : 0;
}
