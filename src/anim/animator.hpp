#pragma once
#include <string>
#include <vector>
#include <glm/glm.hpp>
#include "anim/skeleton.hpp"


// Spielt einen Clip ab und berechnet daraus die Bone-Matrizen fuer den Skinning-Shader.
//
// Der ganze Zustand ist: welcher Clip (clip()), welche Zeit (time()), loop, speed.
// Die Pose wird aus diesen Werten IMMER gleich berechnet. Fuer einen Server/Spielzustand
// reicht deshalb "Clip X, Zeit T"; die Matrizen werden nur im Client ausgewertet (evaluate()).
//
// Benutzung:
//   Animator a;  a.setData(&model.anim());  a.play("lauf");
//   jeden Frame:  a.update(dt);             // Zeit weiter + Matrizen neu
//   zeichnen:     obj.bones = &a.bones();
// WICHTIG: das AnimData (also das SkinnedModel) muss laenger leben als der Animator.
class Animator{

    public:

        Animator() = default;

        // Skelett und Clips setzen (Zeiger, wird nicht kopiert). Setzt Clip/Zeit zurueck, bones = Bind-Pose.
        void setData(const AnimData* data);

        // Clip starten. false, wenn es ihn nicht gibt (dann bleibt alles wie es war).
        bool play(int clipIndex, bool loop = true, float speed = 1.0f);
        bool play(const std::string& name, bool loop = true, float speed = 1.0f);

        // Zeit um dt Sekunden * speed weiter und Matrizen neu berechnen.
        // loop: Zeit springt am Ende zurueck an den Anfang. Ohne loop bleibt sie am Ende stehen (finished()).
        void update(float dt);

        // Zeit direkt setzen (z.B. vom Server empfangen). Wird wie in update() behandelt, rechnet neu.
        void setTime(float t);

        // Rechnet die Matrizen fuer den aktuellen clip()/time() neu aus (update/setTime/play tun das schon)
        void evaluate();

        // Ohne Clip: Bind-Pose (so wie das Mesh modelliert wurde)
        void stop();

        int clip() const { return clipIndex; }              // -1 = keiner
        float time() const { return t; }
        float speed() const { return speedFactor; }
        bool looping() const { return loops; }
        bool finished() const;                              // nur ohne loop: Ende erreicht
        float duration() const;                             // Laenge des aktuellen Clips (0 ohne Clip)

        // Fertig fuer den Shader: pro Joint JointWelt * InverseBind. Gleiche Reihenfolge wie die Joints im Mesh.
        const std::vector<glm::mat4>& bones() const { return boneMatrices; }

        // Die Pose eines Clips zur Zeit t, ohne einen Animator zu benutzen (zum Testen und fuer Tools).
        // clip = nullptr -> Bind-Pose. Schreibt jointCount() Matrizen in out.
        static void evaluate(const Skeleton& skel, const Clip* clip, float time, std::vector<glm::mat4>& out);

    private:

        //Private Variable
        const AnimData* data = nullptr;         // gehoert dem Modell
        int clipIndex = -1;
        float t = 0.0f;
        float speedFactor = 1.0f;
        bool loops = true;
        std::vector<glm::mat4> boneMatrices;    // Ergebnis von evaluate()

};
