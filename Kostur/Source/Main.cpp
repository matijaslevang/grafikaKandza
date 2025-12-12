#include <GL/glew.h>
#include <GLFW/glfw3.h>

#define _USE_MATH_DEFINES
#include <cmath>

#include "../Header/Util.h"

#define NUM_SLICES 40
#define CLAW_THICKNESS 0.02f

GLFWcursor* cursorToken;
GLFWcursor* cursorLever;

// Lower frame collision boundary
const float LOWER_FRAME_TOP = -0.20f;

// Hole bounding box
const float HOLE_LEFT = 0.50f;
const float HOLE_RIGHT = 0.74f;
const float HOLE_BOTTOM = -0.20f;
const float HOLE_TOP = 0.00f;
const float REWARD_LEFT = 0.50f;
const float REWARD_RIGHT = 0.74f;
const float REWARD_TOP = -0.40f;
const float REWARD_BOTTOM = -0.70f;
const float CLAW_WIDTH = 0.07f; // from leftArm/rightArm geometry
const float CLAW_HEIGHT_OFFSET = 0.45f; // rope length + claw offset
const float CLAW_HOME_Y = 0.0f;
const float GRAVITY = -0.001f;   // acceleration
float toyOneVelocity = 0.0f;
float toyTwoVelocity = 0.0f;

// Rezim igre - ako je true onda dozvoliti pomeranje kandze + plava lampica
bool gameMode = false;

bool downwardsMovement = false;

// Rezim nagrade - crvena/zelena lampica
bool prizeMode = false;

float clawUX = 0.0f;
float clawUY = 0.0f;
float clawTipY = 0.0f;
bool clawLowering = false;
bool clawGoingUp = false;
bool clawClosing = true;
bool clawHoldingToy1 = false;
bool clawHoldingToy2 = false;
bool toyOneInSlot = false;
bool toyTwoInSlot = false;
bool toyOneTaken = false;
bool toyTwoTaken = false;

float toyOneUX = 0.0f;
float toyOneUY = 0.0f;
float toyTwoUX = 0.0f;
float toyTwoUY = 0.0f;
bool toyOneFalling = false;
bool toyTwoFalling = false;

// Toy 1 dynamic bounds
float toy1Left = -0.70f + toyOneUX;
float toy1Right = -0.50f + toyOneUX;
float toy1Top = 0.0f + toyOneUY;
float toy1Bottom = -0.20f + toyOneUY;

// Toy 2 dynamic bounds
float toy2Left = -0.40f + toyTwoUX;
float toy2Right = -0.20f + toyTwoUX;
float toy2Top = 0.0f + toyTwoUY;
float toy2Bottom = -0.20f + toyTwoUY;

int screenWidth = 800;
int screenHeight = 800;

unsigned toy1Texture;
unsigned toy2Texture;
unsigned nameTexture;

bool intersects(float clawX, float clawY,
    float left, float right, float bottom, float top)
{
    return !(clawX + CLAW_WIDTH < left ||
        clawX - CLAW_WIDTH > right ||
        clawY < bottom ||
        clawY > top);
}

void clawCallback(GLFWwindow* window, int key, int scancode, int action, int mods) {
    if (key == GLFW_KEY_S && action == GLFW_PRESS) {
        if (gameMode && !clawHoldingToy1 && !clawHoldingToy2) {
            clawClosing = false;
            downwardsMovement = true;
            clawLowering = true;
        }
        else if (gameMode && clawHoldingToy1) {
            clawClosing = false;
            downwardsMovement = true;
            clawHoldingToy1 = false;
            toyOneFalling = true;
            toyOneVelocity = 0.0f;
        }
        else if (gameMode && clawHoldingToy2) {
            clawClosing = false;
            downwardsMovement = true;
            clawHoldingToy2 = false;
            toyTwoFalling = true;
            toyTwoVelocity = 0.0f;
        }
    }
}

void machineCallback(GLFWwindow* window, int button, int action, int mods) {
    if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS) {
        if (!gameMode && !prizeMode) {
            double xpos, ypos;
            glfwGetCursorPos(window, &xpos, &ypos);
            
            float xposNorm = (xpos / screenWidth) * 2 - 1;
            float yposNorm = -((ypos / screenHeight) * 2 - 1);

            if (xposNorm >= -0.65f && xposNorm <= -0.55f && yposNorm <= -0.4f && yposNorm >= -0.7f) {
                gameMode = true;
                clawClosing = false;
                glfwSetCursor(window, cursorLever);
            }
        }
        else if (prizeMode) {
            double xpos, ypos;
            glfwGetCursorPos(window, &xpos, &ypos);

            float xposNorm = (xpos / screenWidth) * 2 - 1;
            float yposNorm = -((ypos / screenHeight) * 2 - 1);

            if (xposNorm >= 0.5f && xposNorm <= 0.74f && yposNorm >= -0.7f && yposNorm <= -0.4f) {
                if (toyOneInSlot) {
                    toyOneInSlot = false;
                    toyOneTaken = true;
                }
                else if (toyTwoInSlot) {
                    toyTwoInSlot = false;
                    toyTwoTaken = true;
                }
                prizeMode = false;
                glfwSetCursor(window, cursorToken);
            }
        }
    }
}

void drawRewardSlot(unsigned int rectangleShader, unsigned int VAOrewardSlot) {
    glUseProgram(rectangleShader);

    glBindVertexArray(VAOrewardSlot);
    glDrawArrays(GL_TRIANGLE_FAN, 0, 4);
}

void drawGlass(unsigned int rectangleShader, unsigned int VAOglass) {
    glUseProgram(rectangleShader);

    glBindVertexArray(VAOglass);
    glDrawArrays(GL_TRIANGLE_FAN, 0, 4);
}

void drawUpperFrame(unsigned int rectangleShader, unsigned int VAOupperFrame) {
    glUseProgram(rectangleShader);

    glBindVertexArray(VAOupperFrame);
    glDrawArrays(GL_TRIANGLE_FAN, 0, 4);
}

void drawLowerFrame(unsigned int rectangleShader, unsigned int VAOlowerFrame) {
    glUseProgram(rectangleShader);

    glBindVertexArray(VAOlowerFrame);
    glDrawArrays(GL_TRIANGLE_FAN, 0, 4);
}

void drawLowerFramePadding(unsigned int rectangleShader, unsigned int VAOlowerFramePadding) {
    glUseProgram(rectangleShader);

    glBindVertexArray(VAOlowerFramePadding);
    glDrawArrays(GL_TRIANGLE_FAN, 0, 4);
}

void drawLamp(unsigned int circleShader, unsigned int VAOlamp) {
    glUseProgram(circleShader);

    if (gameMode) {
        glUniform1f(glGetUniformLocation(circleShader, "red"), 0.0f);
        glUniform1f(glGetUniformLocation(circleShader, "green"), 0.0f);
        glUniform1f(glGetUniformLocation(circleShader, "blue"), 1.0f);
    }
    else if (prizeMode) {
        double t = glfwGetTime();

        bool showRed = fmod(t, 1.0) < 0.5;

        if (showRed) {
            glUniform1f(glGetUniformLocation(circleShader, "red"), 1.0f);
            glUniform1f(glGetUniformLocation(circleShader, "green"), 0.0f);
            glUniform1f(glGetUniformLocation(circleShader, "blue"), 0.0f);
        }
        else {
            glUniform1f(glGetUniformLocation(circleShader, "red"), 0.0f);
            glUniform1f(glGetUniformLocation(circleShader, "green"), 1.0f);
            glUniform1f(glGetUniformLocation(circleShader, "blue"), 0.0f);
        }
    }
    else {
        glUniform1f(glGetUniformLocation(circleShader, "red"), 1.0f);
        glUniform1f(glGetUniformLocation(circleShader, "green"), 1.0f);
        glUniform1f(glGetUniformLocation(circleShader, "blue"), 1.0f);
    }


    glBindVertexArray(VAOlamp); // Podešavanje da se crta koristeći vertekse kruga
    glDrawArrays(GL_TRIANGLE_FAN, 0, NUM_SLICES + 2);
}

void drawHole(unsigned int rectangleShader, unsigned int VAOhole) {
    glUseProgram(rectangleShader);

    glBindVertexArray(VAOhole);
    glDrawArrays(GL_TRIANGLE_FAN, 0, 4);
}

void drawCoinSlotBase(unsigned int rectangleShader, unsigned int VAOcoinSlotBase) {
    glUseProgram(rectangleShader);

    glBindVertexArray(VAOcoinSlotBase);
    glDrawArrays(GL_TRIANGLE_FAN, 0, 4);
}

void drawCoinSlot(unsigned int rectangleShader, unsigned int VAOcoinSlot) {
    glUseProgram(rectangleShader);

    glBindVertexArray(VAOcoinSlot);
    glDrawArrays(GL_TRIANGLE_FAN, 0, 4);
}

void drawToy1(unsigned int toyShader, unsigned int VAOtoy1, float toyOneUX, float toyOneUY) {
    glUseProgram(toyShader);

    glUniform1f(glGetUniformLocation(toyShader, "uX"), toyOneUX);
    glUniform1f(glGetUniformLocation(toyShader, "uY"), toyOneUY);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, toy1Texture);

    glBindVertexArray(VAOtoy1);
    glDrawArrays(GL_TRIANGLE_FAN, 0, 4);
}

void drawToy2(unsigned int toyShader, unsigned int VAOtoy2, float toyTwoUX, float toyTwoUY) {
    glUseProgram(toyShader);

    glUniform1f(glGetUniformLocation(toyShader, "uX"), toyTwoUX);
    glUniform1f(glGetUniformLocation(toyShader, "uY"), toyTwoUY);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, toy2Texture);

    glBindVertexArray(VAOtoy2);
    glDrawArrays(GL_TRIANGLE_FAN, 0, 4);
}

void drawArm(unsigned int shader, unsigned int vao, float x, float y) {
    glUseProgram(shader);
    glUniform1f(glGetUniformLocation(shader, "uX"), x);
    glUniform1f(glGetUniformLocation(shader, "uY"), y);

    glBindVertexArray(vao);
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 12);
}

void drawRope(unsigned int shader, unsigned int VAOrope, float clawX, float clawY) {
    glUseProgram(shader);

    glUniform1f(glGetUniformLocation(shader, "uX"), clawX);
    glUniform1f(glGetUniformLocation(shader, "uY"), clawY);

    if (clawY < -0.3f) {
        glUniform1f(glGetUniformLocation(shader, "multiplication"), 1.5);
    }
    else {
        glUniform1f(glGetUniformLocation(shader, "multiplication"), 1.0);
    }

    glBindVertexArray(VAOrope);
    glDrawArrays(GL_TRIANGLE_FAN, 0, 4);
}

void drawName(unsigned int toyShader, unsigned int VAOname) {
    glUseProgram(toyShader);

    glUniform1f(glGetUniformLocation(toyShader, "uX"), 0.0f);
    glUniform1f(glGetUniformLocation(toyShader, "uY"), 0.0f);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, nameTexture);

    glBindVertexArray(VAOname);
    glDrawArrays(GL_TRIANGLE_FAN, 0, 4);
}

void preprocessTexture(unsigned& texture, const char* filepath) {
    texture = loadImageToTexture(filepath); // Učitavanje teksture
    glBindTexture(GL_TEXTURE_2D, texture); // Vezujemo se za teksturu kako bismo je podesili

    // Generisanje mipmapa - predefinisani različiti formati za lakše skaliranje po potrebi (npr. da postoji 32 x 32 verzija slike, ali i 16 x 16, 256 x 256...)
    glGenerateMipmap(GL_TEXTURE_2D);

    // Podešavanje strategija za wrap-ovanje - šta da radi kada se dimenzije teksture i poligona ne poklapaju
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT); // S - tekseli po x-osi
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT); // T - tekseli po y-osi

    // Podešavanje algoritma za smanjivanje i povećavanje rezolucije: nearest - bira najbliži piksel, linear - usrednjava okolne piksele
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
}

void formVAOs(float* verticesUpperFrame, size_t upperFrameSize, unsigned int& VAOupperFrame,
              float* verticesGlass, size_t glassSize, unsigned int& VAOglass,
              float* verticesLowerFrame, size_t lowerFrameSize, unsigned int& VAOlowerFrame,
              float* verticesLamp, size_t lampSize, unsigned int& VAOlamp,
              float* verticesHole, size_t holeSize, unsigned int& VAOhole,
              float* verticesCoinSlotBase, size_t coinSlotBaseSize, unsigned int& VAOcoinSlotBase,
              float* verticesRewardSlot, size_t rewardSlotSize, unsigned int& VAOrewardSlot,
              float* verticesToy1, size_t toy1Size, unsigned int& VAOtoy1,
              float* verticesToy2, size_t toy2Size, unsigned int& VAOtoy2,
              float* verticesLowerFramePadding, size_t lowerFramePaddingSize, unsigned int& VAOlowerFramePadding,
              float* verticesCoinSlot, size_t coinSlotSize, unsigned int& VAOcoinSlot,
              float* verticesLeftArm, size_t leftArmSize, unsigned int& VAOleftArm,
              float* verticesRightArm, size_t rightArmSize, unsigned int& VAOrightArm,
              float* verticesRope, size_t ropeSize, unsigned int& VAOrope,
              float* verticesLeftArmClosed, size_t leftArmClosedSize, unsigned int& VAOleftArmClosed, 
              float* verticesRightArmClosed, size_t rightArmClosedSize, unsigned int& VAOrightArmClosed,
              float* verticesName, size_t nameSize, unsigned int& VAOname) {
    
    // Upper frame
    unsigned int VBOupperFrame;
    glGenVertexArrays(1, &VAOupperFrame);
    glGenBuffers(1, &VBOupperFrame);

    glBindVertexArray(VAOupperFrame);
    glBindBuffer(GL_ARRAY_BUFFER, VBOupperFrame);
    glBufferData(GL_ARRAY_BUFFER, upperFrameSize, verticesUpperFrame, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(2 * sizeof(float)));
    glEnableVertexAttribArray(1);

    // Glass
    unsigned int VBOglass;
    glGenVertexArrays(1, &VAOglass);
    glGenBuffers(1, &VBOglass);

    glBindVertexArray(VAOglass);
    glBindBuffer(GL_ARRAY_BUFFER, VBOglass);
    glBufferData(GL_ARRAY_BUFFER, glassSize, verticesGlass, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(2 * sizeof(float)));
    glEnableVertexAttribArray(1);

    // Lower frame
    unsigned int VBOlowerFrame;
    glGenVertexArrays(1, &VAOlowerFrame);
    glGenBuffers(1, &VBOlowerFrame);

    glBindVertexArray(VAOlowerFrame);
    glBindBuffer(GL_ARRAY_BUFFER, VBOlowerFrame);
    glBufferData(GL_ARRAY_BUFFER, lowerFrameSize, verticesLowerFrame, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(2 * sizeof(float)));
    glEnableVertexAttribArray(1);

    // Lamp
    unsigned int VBOlamp;
    glGenVertexArrays(1, &VAOlamp);
    glGenBuffers(1, &VBOlamp);

    glBindVertexArray(VAOlamp);
    glBindBuffer(GL_ARRAY_BUFFER, VBOlamp);
    glBufferData(GL_ARRAY_BUFFER, lampSize, verticesLamp, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    // Hole
    unsigned int VBOhole;
    glGenVertexArrays(1, &VAOhole);
    glGenBuffers(1, &VBOhole);

    glBindVertexArray(VAOhole);
    glBindBuffer(GL_ARRAY_BUFFER, VBOhole);
    glBufferData(GL_ARRAY_BUFFER, holeSize, verticesHole, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(2 * sizeof(float)));
    glEnableVertexAttribArray(1);

    // Coin slot rectangle
    unsigned int VBOcoinSlotBase;
    glGenVertexArrays(1, &VAOcoinSlotBase);
    glGenBuffers(1, &VBOcoinSlotBase);

    glBindVertexArray(VAOcoinSlotBase);
    glBindBuffer(GL_ARRAY_BUFFER, VBOcoinSlotBase);
    glBufferData(GL_ARRAY_BUFFER, coinSlotBaseSize, verticesCoinSlotBase, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(2 * sizeof(float)));
    glEnableVertexAttribArray(1);

    // Reward slot
    unsigned int VBOrewardSlot;
    glGenVertexArrays(1, &VAOrewardSlot);
    glGenBuffers(1, &VBOrewardSlot);

    glBindVertexArray(VAOrewardSlot);
    glBindBuffer(GL_ARRAY_BUFFER, VBOrewardSlot);
    glBufferData(GL_ARRAY_BUFFER, rewardSlotSize, verticesRewardSlot, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(2 * sizeof(float)));
    glEnableVertexAttribArray(1);

    // Toy 1
    unsigned int VBOtoy1;
    glGenVertexArrays(1, &VAOtoy1);
    glGenBuffers(1, &VBOtoy1);

    glBindVertexArray(VAOtoy1);
    glBindBuffer(GL_ARRAY_BUFFER, VBOtoy1);
    glBufferData(GL_ARRAY_BUFFER, toy1Size, verticesToy1, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)(2 * sizeof(float)));
    glEnableVertexAttribArray(1);

    // Toy 2
    unsigned int VBOtoy2;
    glGenVertexArrays(1, &VAOtoy2);
    glGenBuffers(1, &VBOtoy2);

    glBindVertexArray(VAOtoy2);
    glBindBuffer(GL_ARRAY_BUFFER, VBOtoy2);
    glBufferData(GL_ARRAY_BUFFER, toy2Size, verticesToy2, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)(2 * sizeof(float)));
    glEnableVertexAttribArray(1);

    // Lower frame padding
    unsigned int VBOlowerFramePadding;
    glGenVertexArrays(1, &VAOlowerFramePadding);
    glGenBuffers(1, &VBOlowerFramePadding);

    glBindVertexArray(VAOlowerFramePadding);
    glBindBuffer(GL_ARRAY_BUFFER, VBOlowerFramePadding);
    glBufferData(GL_ARRAY_BUFFER, lowerFramePaddingSize, verticesLowerFramePadding, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(2 * sizeof(float)));
    glEnableVertexAttribArray(1);

    // Coin slot
    unsigned int VBOcoinSlot;
    glGenVertexArrays(1, &VAOcoinSlot);
    glGenBuffers(1, &VBOcoinSlot);

    glBindVertexArray(VAOcoinSlot);
    glBindBuffer(GL_ARRAY_BUFFER, VBOcoinSlot);
    glBufferData(GL_ARRAY_BUFFER, coinSlotSize, verticesCoinSlot, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(2 * sizeof(float)));
    glEnableVertexAttribArray(1);

    // Claw stuff
    unsigned int VBOleftArm;
    glGenVertexArrays(1, &VAOleftArm);
    glGenBuffers(1, &VBOleftArm);

    glBindVertexArray(VAOleftArm);
    glBindBuffer(GL_ARRAY_BUFFER, VBOleftArm);
    glBufferData(GL_ARRAY_BUFFER, leftArmSize, verticesLeftArm, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(2 * sizeof(float)));
    glEnableVertexAttribArray(1);

    unsigned int VBOrightArm;
    glGenVertexArrays(1, &VAOrightArm);
    glGenBuffers(1, &VBOrightArm);

    glBindVertexArray(VAOrightArm);
    glBindBuffer(GL_ARRAY_BUFFER, VBOrightArm);
    glBufferData(GL_ARRAY_BUFFER, rightArmSize, verticesRightArm, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(2 * sizeof(float)));
    glEnableVertexAttribArray(1);

    unsigned int VBOrope;
    glGenVertexArrays(1, &VAOrope);
    glGenBuffers(1, &VBOrope);

    glBindVertexArray(VAOrope);
    glBindBuffer(GL_ARRAY_BUFFER, VBOrope);
    glBufferData(GL_ARRAY_BUFFER, ropeSize, verticesRope, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(2 * sizeof(float)));
    glEnableVertexAttribArray(1);

    unsigned int VBOleftArmClosed;
    glGenVertexArrays(1, &VAOleftArmClosed);
    glGenBuffers(1, &VBOleftArmClosed);

    glBindVertexArray(VAOleftArmClosed);
    glBindBuffer(GL_ARRAY_BUFFER, VBOleftArmClosed);
    glBufferData(GL_ARRAY_BUFFER, leftArmClosedSize, verticesLeftArmClosed, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(2 * sizeof(float)));
    glEnableVertexAttribArray(1);

    unsigned int VBOrightArmClosed;
    glGenVertexArrays(1, &VAOrightArmClosed);
    glGenBuffers(1, &VBOrightArmClosed);

    glBindVertexArray(VAOrightArmClosed);
    glBindBuffer(GL_ARRAY_BUFFER, VBOrightArmClosed);
    glBufferData(GL_ARRAY_BUFFER, rightArmClosedSize, verticesRightArmClosed, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(2 * sizeof(float)));
    glEnableVertexAttribArray(1);

    // Name texture

    unsigned int VBOname;
    glGenVertexArrays(1, &VAOname);
    glGenBuffers(1, &VBOname);

    glBindVertexArray(VAOname);
    glBindBuffer(GL_ARRAY_BUFFER, VBOname);
    glBufferData(GL_ARRAY_BUFFER, nameSize, verticesName, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)(2 * sizeof(float)));
    glEnableVertexAttribArray(1);
}

// Main fajl funkcija sa osnovnim komponentama OpenGL programa

// Projekat je dozvoljeno pisati počevši od ovog kostura
// Toplo se preporučuje razdvajanje koda po fajlovima (i eventualno potfolderima) !!!
// Srećan rad!
int main()
{
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWmonitor* monitor = glfwGetPrimaryMonitor();
    const GLFWvidmode* mode = glfwGetVideoMode(monitor);
    screenWidth = mode->width;
    screenHeight = mode->height;
    GLFWwindow* window = glfwCreateWindow(screenWidth, screenHeight, "Kandza", monitor, NULL);
    if (window == NULL) return endProgram("Prozor nije uspeo da se kreira.");
    glfwMakeContextCurrent(window);

    glfwSetKeyCallback(window, clawCallback);
    glfwSetMouseButtonCallback(window, machineCallback);

    cursorToken = loadImageToCursor("Resources/token.png");
    cursorLever = loadImageToCursor("Resources/lever.png");
    glfwSetCursor(window, cursorToken);

    if (glewInit() != GLEW_OK) return endProgram("GLEW nije uspeo da se inicijalizuje.");

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    preprocessTexture(toy1Texture, "Resources/bunny.png");
    preprocessTexture(toy2Texture, "Resources/labubu.png");
    preprocessTexture(nameTexture, "Resources/name.png");

    unsigned int rectangleShader = createShader("rectangle.vert", "rectangle.frag");
    glUseProgram(rectangleShader);
    unsigned int toyShader = createShader("toy.vert", "toy.frag");
    unsigned int circleShader = createShader("circle.vert", "circle.frag");
    unsigned int clawShader = createShader("claw.vert", "claw.frag");
    unsigned int ropeShader = createShader("rope.vert", "rope.frag");

    float verticesUpperFrame[] = {
        -0.8f, 0.9f, 0.784f, 0.749f, 0.906f, 1.0f,
        -0.8f, 0.6f, 0.784f, 0.749f, 0.906f, 1.0f,
        0.8f, 0.6f, 0.784f, 0.749f, 0.906f, 1.0f,
        0.8f, 0.9f, 0.784f, 0.749f, 0.906f, 1.0f,
        // x, y, r, g, b, a
    };

    float verticesGlass[] = {
        -0.8f, 0.6f, 1.0f, 1.0f, 1.0f, 0.2f,
        -0.8f, -0.2f, 1.0f, 1.0f, 1.0f, 0.2f,
        0.8f, -0.2f, 1.0f, 1.0f, 1.0f, 0.2f,
        0.8f, 0.6f, 1.0f, 1.0f, 1.0f, 0.2f,
    };

    float verticesLowerFrame[] = {
        -0.8f, -0.2f, 0.784f, 0.749f, 0.906f, 1.0f,
        -0.8f, -0.9f, 0.784f, 0.749f, 0.906f, 1.0f,
        0.8f, -0.9f, 0.784f, 0.749f, 0.906f, 1.0f,
        0.8f, -0.2f, 0.784f, 0.749f, 0.906f, 1.0f,
        // x, y, r, g, b, a
    };

    float verticesLamp[(NUM_SLICES + 2) * 2];

    float xc = 0.0f, yc = 0.75f, r = 0.05f;
    verticesLamp[0] = xc;
    verticesLamp[1] = yc;
    for (int i = 1; i < NUM_SLICES + 2; ++i) {
        float angle = i * 2 * M_PI / NUM_SLICES;
        verticesLamp[i * 2] = cos(angle) * r + xc;
        verticesLamp[i * 2 + 1] = sin(angle) * r * 1.777f + yc;
    }

    float verticesLowerFramePadding[] = {
        -0.8f, -0.2f, 0.784f, 0.749f, 0.906f, 1.0f,
        -0.8f, -0.4f, 0.784f, 0.749f, 0.906f, 1.0f,
        0.8f, -0.4f, 0.784f, 0.749f, 0.906f, 1.0f,
        0.8f, -0.2f, 0.784f, 0.749f, 0.906f, 1.0f,
    };

    float verticesHole[] = {
        0.50f, 0.0f, 0.784f, 0.749f, 0.906f, 1.0f,
        0.50f, -0.2f, 0.784f, 0.749f, 0.906f, 1.0f,
        0.74f, -0.2f, 0.784f, 0.749f, 0.906f, 1.0f,
        0.74f, 0.0f, 0.784f, 0.749f, 0.906f, 1.0f,
    };

    float verticesCoinSlotBase[] = {
        -0.65f, -0.4f, 0.5137f, 0.5137f, 0.5137f, 1.0f,
        -0.65f, -0.7f, 0.5137f, 0.5137f, 0.5137f, 1.0f,
        -0.55f, -0.7f, 0.5137f, 0.5137f, 0.5137f, 1.0f,
        -0.55f, -0.4f, 0.5137f, 0.5137f, 0.5137f, 1.0f,
    };

    float verticesCoinSlot[] = {
        -0.605f, -0.45f, 0.0f, 0.0f, 0.0f, 1.0f,
        -0.605f, -0.65f, 0.0f, 0.0f, 0.0f, 1.0f,
        -0.595f, -0.65f, 0.0f, 0.0f, 0.0f, 1.0f,
        -0.595f, -0.45f, 0.0f, 0.0f, 0.0f, 1.0f,
    };

    float verticesRewardSlot[] = {
        0.50f, -0.4f, 0.3f, 0.3f, 0.3f, 1.0f,
        0.50f, -0.7f, 0.3f, 0.3f, 0.3f, 1.0f,
        0.74f, -0.7f, 0.3f, 0.3f, 0.3f, 1.0f,
        0.74f, -0.4f, 0.3f, 0.3f, 0.3f, 1.0f,
    };

    float verticesToy1[] = {
        -0.7f, 0.2f, 0.0f, 1.0f, // gornje levo teme
        -0.7f, -0.2f, 0.0f, 0.0f, // donje levo teme
        -0.5f, -0.2f, 1.0f, 0.0f, // donje desno teme
        -0.5f, 0.2f, 1.0f, 1.0f, // gornje desno teme
    };

    float verticesToy2[] = {
        -0.4f, 0.2f, 0.0f, 1.0f, // gornje levo teme
        -0.4f, -0.2f, 0.0f, 0.0f, // donje levo teme
        -0.2f, -0.2f, 1.0f, 0.0f, // donje desno teme
        -0.2f, 0.2f, 1.0f, 1.0f, // gornje desno teme
    };

    float leftArmRaw[] = {
        -0.014f, 0.451f,
        -0.035f, 0.36f,
        -0.063f, 0.297f,
        -0.07f,  0.255f,
        -0.063f, 0.22f,
        -0.042f, 0.206f
    };

    float leftArm[6 * 2 * 6];   // 6 points → each becomes 2 vertices → each has 6 floats (x,y,r,g,b,a)

    for (int i = 0; i < 6; i++) {
        float x = leftArmRaw[i * 2];
        float y = leftArmRaw[i * 2 + 1];

        // left side vertex
        leftArm[i * 12 + 0] = x - CLAW_THICKNESS;
        leftArm[i * 12 + 1] = y;
        leftArm[i * 12 + 2] = 0.3f; leftArm[i * 12 + 3] = 0.3f; leftArm[i * 12 + 4] = 0.3f; leftArm[i * 12 + 5] = 1.0f;

        // right side vertex
        leftArm[i * 12 + 6] = x + CLAW_THICKNESS;
        leftArm[i * 12 + 7] = y;
        leftArm[i * 12 + 8] = 0.3f; leftArm[i * 12 + 9] = 0.3f; leftArm[i * 12 + 10] = 0.3f; leftArm[i * 12 + 11] = 1.0f;
    }

    float rightArmRaw[] = {
     0.014f, 0.451f,
     0.035f, 0.36f,
     0.063f, 0.297f,
     0.07f,  0.255f,
     0.063f, 0.22f,
     0.042f, 0.206f
    };

    float rightArm[6 * 2 * 6];

    for (int i = 0; i < 6; i++) {
        float x = rightArmRaw[i * 2];
        float y = rightArmRaw[i * 2 + 1];

        // left side
        rightArm[i * 12 + 0] = x - CLAW_THICKNESS;
        rightArm[i * 12 + 1] = y;
        rightArm[i * 12 + 2] = 0.3f; rightArm[i * 12 + 3] = 0.3f; rightArm[i * 12 + 4] = 0.3f; rightArm[i * 12 + 5] = 1.0f;

        // right side
        rightArm[i * 12 + 6] = x + CLAW_THICKNESS;
        rightArm[i * 12 + 7] = y;
        rightArm[i * 12 + 8] = 0.3f; rightArm[i * 12 + 9] = 0.3f; rightArm[i * 12 + 10] = 0.3f; rightArm[i * 12 + 11] = 1.0f;
    }

    float ropeVertices[] = {
        //  x      y       r     g     b     a
        -0.01f,  0.90f,   0.40f, 0.26f, 0.13f, 1.0f,   // top-left
        -0.01f,  0.45f,   0.40f, 0.26f, 0.13f, 1.0f,   // bottom-left
         0.01f,  0.45f,   0.40f, 0.26f, 0.13f, 1.0f,   // bottom-right
         0.01f,  0.90f,   0.40f, 0.26f, 0.13f, 1.0f    // top-right
    };

    float leftArmClosedRaw[] = {
        -0.020f, 0.451f,
        -0.025f, 0.36f,
        -0.030f, 0.297f,
        -0.032f, 0.255f,
        -0.030f, 0.22f,
        -0.025f, 0.206f
    };

    float rightArmClosedRaw[] = {
         0.020f, 0.451f,
         0.025f, 0.36f,
         0.030f, 0.297f,
         0.032f, 0.255f,
         0.030f, 0.22f,
         0.025f, 0.206f
    };

    float leftArmClosed[6 * 2 * 6];
    for (int i = 0; i < 6; i++) {
        float x = leftArmClosedRaw[i * 2];
        float y = leftArmClosedRaw[i * 2 + 1];

        leftArmClosed[i * 12 + 0] = x - CLAW_THICKNESS;
        leftArmClosed[i * 12 + 1] = y;
        leftArmClosed[i * 12 + 2] = 0.3f; leftArmClosed[i * 12 + 3] = 0.3f;
        leftArmClosed[i * 12 + 4] = 0.3f; leftArmClosed[i * 12 + 5] = 1.0f;

        leftArmClosed[i * 12 + 6] = x + CLAW_THICKNESS;
        leftArmClosed[i * 12 + 7] = y;
        leftArmClosed[i * 12 + 8] = 0.3f; leftArmClosed[i * 12 + 9] = 0.3f;
        leftArmClosed[i * 12 + 10] = 0.3f; leftArmClosed[i * 12 + 11] = 1.0f;
    }

    float rightArmClosed[6 * 2 * 6];
    for (int i = 0; i < 6; i++) {
        float x = rightArmClosedRaw[i * 2];
        float y = rightArmClosedRaw[i * 2 + 1];

        rightArmClosed[i * 12 + 0] = x - CLAW_THICKNESS;
        rightArmClosed[i * 12 + 1] = y;
        rightArmClosed[i * 12 + 2] = 0.3f; rightArmClosed[i * 12 + 3] = 0.3f;
        rightArmClosed[i * 12 + 4] = 0.3f; rightArmClosed[i * 12 + 5] = 1.0f;

        rightArmClosed[i * 12 + 6] = x + CLAW_THICKNESS;
        rightArmClosed[i * 12 + 7] = y;
        rightArmClosed[i * 12 + 8] = 0.3f; rightArmClosed[i * 12 + 9] = 0.3f;
        rightArmClosed[i * 12 + 10] = 0.3f; rightArmClosed[i * 12 + 11] = 1.0f;
    }

    float verticesName[] = {
        0.6f, 1.0f, 0.0f, 1.0f, // gornje levo teme
        0.6f, 0.91f, 0.0f, 0.0f, // donje levo teme
        1.0f, 0.91f, 1.0f, 0.0f, // donje desno teme
        1.0f, 1.0f, 1.0f, 1.0f, // gornje desno teme
    };

    unsigned int VAOupperFrame;
    unsigned int VAOglass;
    unsigned int VAOlowerFrame;
    unsigned int VAOlamp;
    unsigned int VAOhole;
    unsigned int VAOcoinSlotBase;
    unsigned int VAOrewardSlot;
    unsigned int VAOtoy1;
    unsigned int VAOtoy2;
    unsigned int VAOlowerFramePadding;
    unsigned int VAOcoinSlot;
    unsigned int VAOleftArm;
    unsigned int VAOrightArm;
    unsigned int VAOrope;
    unsigned int VAOleftArmClosed;
    unsigned int VAOrightArmClosed;
    unsigned int VAOname;

    formVAOs(verticesUpperFrame, sizeof(verticesUpperFrame), VAOupperFrame,
        verticesGlass, sizeof(verticesGlass), VAOglass,
        verticesLowerFrame, sizeof(verticesLowerFrame), VAOlowerFrame,
        verticesLamp, sizeof(verticesLamp), VAOlamp,
        verticesHole, sizeof(verticesHole), VAOhole,
        verticesCoinSlotBase, sizeof(verticesCoinSlotBase), VAOcoinSlotBase,
        verticesRewardSlot, sizeof(verticesRewardSlot), VAOrewardSlot,
        verticesToy1, sizeof(verticesToy1), VAOtoy1,
        verticesToy2, sizeof(verticesToy2), VAOtoy2,
        verticesLowerFramePadding, sizeof(verticesLowerFramePadding), VAOlowerFramePadding,
        verticesCoinSlot, sizeof(verticesCoinSlot), VAOcoinSlot,
        leftArm, sizeof(leftArm), VAOleftArm,
        rightArm, sizeof(rightArm), VAOrightArm,
        ropeVertices, sizeof(ropeVertices), VAOrope,
        leftArmClosed, sizeof(leftArmClosed), VAOleftArmClosed,
        rightArmClosed, sizeof(rightArmClosed), VAOrightArmClosed,
        verticesName, sizeof(verticesName), VAOname);

    glClearColor(0.2f, 0.8f, 0.6f, 1.0f);

    while (!glfwWindowShouldClose(window))
    {
        double initFrameTime = glfwGetTime();

        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) {
            break;
        }

        if (clawGoingUp) {
            clawUY += 0.003f;
            if (clawHoldingToy1) {
                toyOneUY += 0.003f;
            }
            else if (clawHoldingToy2) {
                toyTwoUY += 0.003f;
            }

            if (clawUY >= CLAW_HOME_Y)
            {
                clawUY = CLAW_HOME_Y;
                clawGoingUp = false;
                downwardsMovement = false;
            }
        }

        if (toyOneFalling)
        {
            toyOneVelocity += GRAVITY;      // accelerate down
            toyOneUY += toyOneVelocity;     // move toy

            float toyX = -0.6f + toyOneUX;
            float toyY = -0.2f + toyOneUY;

            // ---------- 1. COLLISION WITH BOTTOM FRAME ----------
            

            // ---------- 2. COLLISION WITH REWARD SLOT ----------
            if (toyX >= REWARD_LEFT && toyX <= REWARD_RIGHT &&
                toyY <= REWARD_BOTTOM)
            {
                toyOneUY = 0.2f + REWARD_BOTTOM;   // falls to bottom of slot
                toyOneFalling = false;
                prizeMode = true;
                clawClosing = true;
                downwardsMovement = false;
                gameMode = false;
                toy1Left = -0.70f + toyOneUX;
                toy1Right = -0.50f + toyOneUX;
                toy1Top = 0.20f + toyOneUY;
                toy1Bottom = -0.20f + toyOneUY;
                toyOneInSlot = true;
            }
            else if (toyY <= LOWER_FRAME_TOP && -0.5f + toyOneUX < REWARD_LEFT)
            {
                toyOneUY = 0.2f + LOWER_FRAME_TOP;
                toyOneFalling = false;
                downwardsMovement = false;
                toy1Left = -0.70f + toyOneUX;
                toy1Right = -0.50f + toyOneUX;
                toy1Top = 0.20f + toyOneUY;
                toy1Bottom = -0.20f + toyOneUY;
            }
        }


        if (toyTwoFalling)
        {
            toyTwoVelocity += GRAVITY;
            toyTwoUY += toyTwoVelocity;

            float toyX = -0.3f + toyTwoUX;
            float toyY = -0.2f + toyTwoUY;

            // ---------- 2. COLLISION WITH REWARD SLOT ----------
            if (toyX >= REWARD_LEFT && toyX <= REWARD_RIGHT &&
                toyY <= REWARD_BOTTOM)
            {
                toyTwoUY = 0.2f + REWARD_BOTTOM;   // falls to bottom of slot
                toyTwoFalling = false;
                downwardsMovement = false;
                prizeMode = true;
                clawClosing = true;
                gameMode = false;
                toy2Left = -0.40f + toyTwoUX;
                toy2Right = -0.20f + toyTwoUX;
                toy2Top = 0.0f + toyTwoUY;
                toy2Bottom = -0.20f + toyTwoUY;
                toyTwoInSlot = true;
            }
            else if (toyY <= LOWER_FRAME_TOP && (toyX < REWARD_LEFT || toyX > REWARD_RIGHT))
            {
                toyTwoUY = 0.2f + LOWER_FRAME_TOP;
                toyTwoFalling = false;
                downwardsMovement = false;
                toy2Left = -0.40f + toyTwoUX;
                toy2Right = -0.20f + toyTwoUX;
                toy2Top = 0.0f + toyTwoUY;
                toy2Bottom = -0.20f + toyTwoUY;
            }
        }

        if (downwardsMovement && clawLowering)
        {
            clawUY -= 0.003f;

            float lowestClawVertex = 0.206f;
            clawTipY = lowestClawVertex + clawUY;

            // 1. COLLISION WITH LOWER FRAME TOP
            if (clawTipY <= LOWER_FRAME_TOP)
            {
                clawUY = LOWER_FRAME_TOP - lowestClawVertex;
                clawLowering = false;
                clawGoingUp = true;
            }

            // 2. COLLISION WITH HOLE
            if (intersects(clawUX, clawTipY,
                HOLE_LEFT, HOLE_RIGHT, HOLE_BOTTOM, HOLE_TOP)) {
                clawLowering = false;
                clawGoingUp = true;
            }

            // 3. COLLISION WITH TOY 1
            if (intersects(clawUX, clawTipY,
                toy1Left, toy1Right, toy1Bottom, toy1Top))
            {
                clawHoldingToy1 = true;     // grab it
                clawLowering = false;
                clawClosing = true;
                clawGoingUp = true;
            }

            // 4. COLLISION WITH TOY 2
            if (intersects(clawUX, clawTipY,
                toy2Left, toy2Right, toy2Bottom, toy2Top))
            {
                clawHoldingToy2 = true;
                clawLowering = false;
                clawClosing = true;
                clawGoingUp = true;
            }
        }

        if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS && gameMode && !downwardsMovement) {
            clawUX -= 0.003;
            if (clawHoldingToy1) {
                toyOneUX -= 0.003f;
            }
            else if (clawHoldingToy2) {
                toyTwoUX -= 0.003f;
            }
        }
        if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS && gameMode && !downwardsMovement) {
            clawUX += 0.003;
            if (clawHoldingToy1) {
                toyOneUX += 0.003f;
            }
            else if (clawHoldingToy2) {
                toyTwoUX += 0.003f;
            }
        }

        glClear(GL_COLOR_BUFFER_BIT);
        
        drawName(toyShader, VAOname);
        drawLowerFrame(rectangleShader, VAOlowerFrame);
        drawRewardSlot(rectangleShader, VAOrewardSlot);
        if (!toyOneTaken) {
            drawToy1(toyShader, VAOtoy1, toyOneUX, toyOneUY);
        }
        if (!toyTwoTaken) {
            drawToy2(toyShader, VAOtoy2, toyTwoUX, toyTwoUY);
        }
        drawLowerFramePadding(rectangleShader, VAOlowerFramePadding);
        drawHole(rectangleShader, VAOhole);

        drawRope(ropeShader, VAOrope, clawUX, clawUY);

        if (clawClosing) {
            drawArm(clawShader, VAOleftArmClosed, clawUX, clawUY);
            drawArm(clawShader, VAOrightArmClosed, clawUX, clawUY);
        }
        else {
            drawArm(clawShader, VAOleftArm, clawUX, clawUY);
            drawArm(clawShader, VAOrightArm, clawUX, clawUY);
        }

        drawGlass(rectangleShader, VAOglass);
        drawUpperFrame(rectangleShader, VAOupperFrame);
        drawLamp(circleShader, VAOlamp);
        drawCoinSlotBase(rectangleShader, VAOcoinSlotBase);
        drawCoinSlot(rectangleShader, VAOcoinSlot);

        glfwSwapBuffers(window);
        glfwPollEvents();

        while (glfwGetTime() - initFrameTime < 1 / 75.0) {}
    }

    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}