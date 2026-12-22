#pragma once
#include <string>
#include <vector>
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>


// Alles hier ist reine Rechnerei (kein SDL, keine GPU): so kann man es ohne Fenster testen.
//
// Begriffe:
//   Joint  = ein Knochen-Gelenk. Jeder Joint hat einen Eltern-Joint (oder keinen = Wurzel).
//   Pose   = Position/Drehung/Groesse jedes Joints relativ zu seinem Eltern-Joint (TRS).
//   Bind-Pose = die Ruhepose, in der das Mesh modelliert wurde.
//   Inverse-Bind-Matrix (IBM) = macht aus einem Punkt im Mesh einen Punkt im Joint-Raum.
//   Bone-Matrix = JointWeltMatrix * IBM. Das ist, was der Shader pro Joint bekommt.


// Ein Joint-Zustand: Position, Drehung (Quaternion), Groesse
struct JointTRS{
    glm::vec3 t = glm::vec3(0.0f);
    glm::quat r = glm::quat(1.0f, 0.0f, 0.0f, 0.0f);    // glm: (w, x, y, z), Einheit = keine Drehung
    glm::vec3 s = glm::vec3(1.0f);
};


// Das Skelett: wird einmal beim Laden gefuellt und aendert sich nie.
// Alle Vektoren haben genau jointCount() Eintraege, gleicher Index = gleicher Joint
// (Index = Platz in der joints-Liste der glTF-Skin, den auch die Vertices benutzen).
struct Skeleton{

    std::vector<std::string> names;         // zum Nachschlagen/Debuggen
    std::vector<int> parent;                // Index des Eltern-Joints, -1 = Wurzel
    std::vector<JointTRS> bind;             // Ruhepose, relativ zum Eltern-Joint
    std::vector<glm::mat4> inverseBind;     // Inverse-Bind-Matrix pro Joint
    std::vector<glm::mat4> outerWorld;      // Nodes ohne Joint zwischen Joint und Eltern-Joint (bei Wurzeln: alles darueber), sonst Einheit
    std::vector<int> order;                 // Berechnungsreihenfolge: Eltern kommen immer VOR ihren Kindern

    int jointCount() const { return (int)parent.size(); }

};


// Wie zwischen zwei Keyframes gerechnet wird
enum class Interp { Step, Linear };         // Step = springt, Linear = gleitet (Rotation: Slerp)

// Was ein Channel veraendert
enum class AnimPath { Translation, Rotation, Scale };


// Ein Channel = die Keyframes EINER Eigenschaft (z.B. Rotation) EINES Joints.
// times[i] gehoert zu values[i]. Zeiten steigen immer (glTF verlangt das).
// Translation/Scale nutzen values[i].xyz, Rotation nutzt xyzw (glTF-Reihenfolge, w zuletzt).
struct Channel{
    int joint = 0;
    AnimPath path = AnimPath::Translation;
    Interp interp = Interp::Linear;
    std::vector<float> times;               // Sekunden
    std::vector<glm::vec4> values;
};


// Ein Clip = eine Animation ("lauf", "idle", ...) mit allen ihren Channels
struct Clip{
    std::string name;
    float duration = 0.0f;                  // Sekunden = letzte Keyframe-Zeit
    std::vector<Channel> channels;
};


// Skelett und alle Clips einer Datei zusammen (so liefert es der Loader)
struct AnimData{
    Skeleton skeleton;
    std::vector<Clip> clips;

    // Index des Clips mit diesem Namen, oder -1
    int findClip(const std::string& name) const{
        for(size_t i = 0; i < clips.size(); i++)
            if(clips[i].name == name) return (int)i;
        return -1;
    }
};
