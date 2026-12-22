#include "anim/animator.hpp"
#include <algorithm>
#include <cmath>
#include <glm/gtc/matrix_transform.hpp>


// Den Keyframe-Wert zur Zeit t in einem Channel finden.
static glm::vec4 sampleChannel(const Channel& c, float t){

    // Vor dem ersten / nach dem letzten Keyframe: der Randwert (kein Hochrechnen)
    if(t <= c.times.front()) return c.values.front();
    if(t >= c.times.back()) return c.values.back();

    // Binaersuche: i = der letzte Keyframe, dessen Zeit <= t ist. Dann liegt t zwischen i und i+1.
    size_t i = (size_t)(std::upper_bound(c.times.begin(), c.times.end(), t) - c.times.begin()) - 1;

    if(c.interp == Interp::Step) return c.values[i];

    float t0 = c.times[i], t1 = c.times[i + 1];
    float a = (t1 > t0) ? (t - t0) / (t1 - t0) : 0.0f;      // 0..1 zwischen den beiden Keyframes

    if(c.path == AnimPath::Rotation){
        // Quaternion-Interpolation: Slerp laeuft auf dem kuerzesten Weg mit gleichmaessiger Winkelgeschwindigkeit
        glm::quat q0(c.values[i].w, c.values[i].x, c.values[i].y, c.values[i].z);          // glTF: xyzw -> glm: wxyz
        glm::quat q1(c.values[i + 1].w, c.values[i + 1].x, c.values[i + 1].y, c.values[i + 1].z);
        glm::quat q = glm::normalize(glm::slerp(q0, q1, a));
        return glm::vec4(q.x, q.y, q.z, q.w);
    }
    return glm::mix(c.values[i], c.values[i + 1], a);       // Position/Groesse: gerade Linie
}


void Animator::evaluate(const Skeleton& skel, const Clip* clip, float time, std::vector<glm::mat4>& out){

    int n = skel.jointCount();
    out.assign(n, glm::mat4(1.0f));
    if(n == 0) return;

    // 1. Start: jeder Joint in Ruhepose, dann die Channels darueber
    std::vector<JointTRS> local = skel.bind;
    if(clip){
        for(const Channel& c : clip->channels){
            if(c.times.empty() || c.times.size() != c.values.size()) continue;      // kaputter Channel
            if(c.joint < 0 || c.joint >= n) continue;
            glm::vec4 v = sampleChannel(c, time);
            JointTRS& j = local[c.joint];
            if(c.path == AnimPath::Translation) j.t = glm::vec3(v);
            else if(c.path == AnimPath::Scale) j.s = glm::vec3(v);
            else j.r = glm::quat(v.w, v.x, v.y, v.z);
        }
    }

    // 2. Welt-Matrix jedes Joints: Eltern zuerst (order), dann world = parentWorld * local.
    //    Eine Wurzel hat keinen Eltern-Joint, outerWorld = Nodes ohne Joint darueber.
    std::vector<glm::mat4> world(n);
    for(int j : skel.order){
        glm::mat4 m = glm::translate(glm::mat4(1.0f), local[j].t)
                    * glm::mat4_cast(glm::normalize(local[j].r))
                    * glm::scale(glm::mat4(1.0f), local[j].s);
        int p = skel.parent[j];
        world[j] = (p >= 0 ? world[p] * skel.outerWorld[j] : skel.outerWorld[j]) * m;
        // 3. Bone-Matrix: erst in den Joint-Raum (inverseBind), dann dahin, wo der Joint jetzt ist
        out[j] = world[j] * skel.inverseBind[j];
    }
}


void Animator::setData(const AnimData* d){
    data = d;
    clipIndex = -1;
    t = 0.0f;
    evaluate();
}


bool Animator::play(int index, bool loop, float speed){
    if(!data || index < 0 || index >= (int)data->clips.size()) return false;
    clipIndex = index;
    loops = loop;
    speedFactor = speed;
    t = (!loop && speed < 0.0f) ? duration() : 0.0f;       // rueckwaerts ohne Loop: am Ende anfangen
    evaluate();
    return true;
}


bool Animator::play(const std::string& name, bool loop, float speed){
    return data && play(data->findClip(name), loop, speed);
}


void Animator::stop(){
    clipIndex = -1;
    t = 0.0f;
    evaluate();
}


float Animator::duration() const{
    return (data && clipIndex >= 0) ? data->clips[clipIndex].duration : 0.0f;
}


bool Animator::finished() const{
    if(clipIndex < 0 || loops) return false;
    return speedFactor < 0.0f ? t <= 0.0f : t >= duration();
}


void Animator::setTime(float newTime){
    float d = duration();
    if(d <= 0.0f) newTime = 0.0f;                           // kein Clip oder Standbild
    else if(loops){
        newTime = newTime - d * std::floor(newTime / d);    // Rest nach Division, auch fuer negative Zeiten >= 0
        if(newTime >= d) newTime = 0.0f;                    // Rundungsfehler an der Kante
    }
    else newTime = std::clamp(newTime, 0.0f, d);
    t = newTime;
    evaluate();
}


void Animator::update(float dt){
    setTime(t + dt * speedFactor);
}


void Animator::evaluate(){
    if(!data){ boneMatrices.clear(); return; }
    const Clip* c = clipIndex >= 0 ? &data->clips[clipIndex] : nullptr;
    evaluate(data->skeleton, c, t, boneMatrices);
}
