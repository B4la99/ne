#pragma once
#include <glm/glm.hpp>


// Freie Kamera (Fly-Cam): Position + zwei Winkel
// yaw = nach links/rechts drehen, pitch = nach oben/unten schauen
class Camera{

    public:

        Camera() = default;

        // Einstellungen (Standardwerte stehen unten bei den Variablen)
        void setPosition(const glm::vec3& p) { pos = p; }
        void setSpeed(float s) { speed = s; }               // Einheiten pro Sekunde
        void setSensitivity(float s) { sens = s; }          // Radiant pro Pixel Mausbewegung
        void setFov(float degrees) { fov = degrees; }       // Oeffnungswinkel in Grad

        // Pro Frame: Maus drehen (dx, dy = Mausbewegung in diesem Frame)
        void look(float dx, float dy);

        // Pro Frame: bewegen. Eingaben je -1..1, dt = Zeit seit dem letzten Frame
        // fwd = vor/zurueck, side = rechts/links, lift = hoch/runter
        void move(float fwd, float side, float lift, float dt);

        // Fuer die Matrizen: proj * view * model
        glm::mat4 view() const;
        glm::mat4 proj(float aspect) const;     // aspect = Breite / Hoehe

        glm::vec3 position() const { return pos; }
        glm::vec3 forward() const;              // Blickrichtung (Laenge 1)
        glm::vec3 right() const;                // Richtung nach rechts (Laenge 1)

    private:

        //Private Variable
        glm::vec3 pos = glm::vec3(0.0f);
        float yaw = 0.0f;           // 0 = Blick Richtung -Z
        float pitch = 0.0f;         // 0 = geradeaus
        float speed = 4.0f;
        float sens = 0.0025f;
        float fov = 60.0f;
        float nearPlane = 0.1f;     // naeher wird nichts gezeichnet
        float farPlane = 100.0f;    // weiter weg auch nicht

};
