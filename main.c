#include <GL/glut.h>
#include <stdlib.h>
#include <stdio.h>
#include <math.h>
#include <SOIL/SOIL.h>

// Davi Paiva Souza - 222481
// Antonio Carlos Rosendo da Silva - 174258

GLuint idTextura;
static int rot = 0;
static float zoom = -15.0f;

// -----------------------------------------------------------------------
// VARIÁVEIS DA MÁQUINA DE ESTADOS
// -----------------------------------------------------------------------
static float abertura_cortina = 0.0f;
static float intensidade_luz  = 1.0f;

// Estados da animação:
// ATO 1 - Chegada
//   0: 4 espectadores caminham pelo corredor até a fileira certa
//   1: Caminham horizontalmente até seus assentos e sentam
// ATO 2 - Sessão começa
//   2: Luzes se apagam gradualmente
//   3: Cortina abre
//   4: Zoom in suave
// ATO 3 - Durante o filme
//   5: Pausa assistindo
//   6: Esp. 3 se levanta e vai ao corredor
//  61: Esp. 3 caminha ao fundo buscar pipoca
//   7: Esp. 3 voltando (fase 1 - corredor)
//  71: Esp. 3 entrando no assento com pipoca
//   8: Esp. 1 e 2 reagem a uma cena (levantam os braços)
//   9: Pausa final assistindo
// ATO 4 - Fim do filme
//  10: Cortina fecha
//  11: Luzes acendem
//  12: Espectadores se levantam + zoom volta
//  13: Espectadores caminham para fora
//  14: Fim (pressionie ESPAÇO para reiniciar)
static int estado_animacao = 0;
static int timer_pausa = 0;

// -----------------------------------------------------------------------
// ESPECTADORES (4 personagens)
// -----------------------------------------------------------------------
typedef struct {
    float x, z;
    float dest_x, dest_z;
    float arm_angle;   // ângulo do braço para reação
    int   sentado;
    float r, g, b;     // cor da camisa
} Espectador;

static Espectador esp[4];

// Posições X de cada assento (fileira do meio, z = -1)
static const float SEAT_X[4] = { -3.5f, -1.5f, 1.5f, 3.5f };
static const float SEAT_Z    = -1.0f;

// Cada par entra por um lado do corredor
static const float CORR_X[4]   = { -5.0f, -5.0f,  5.0f,  5.0f };
static const float CORR_Z_INI[4] = { 11.0f, 13.0f, 11.0f, 13.0f };

static float pipoca_x = 0.0f, pipoca_z = 0.0f;
static int   tem_pipoca = 0;

void initEspectadores(void) {
    float cores[4][3] = {
        {0.1f, 0.5f, 0.2f},   // verde
        {0.1f, 0.2f, 0.6f},   // azul
        {0.6f, 0.1f, 0.1f},   // vermelho
        {0.5f, 0.4f, 0.0f}    // amarelo
    };
    for (int i = 0; i < 4; i++) {
        esp[i].x         = CORR_X[i];
        esp[i].z         = CORR_Z_INI[i];
        esp[i].dest_x    = CORR_X[i];
        esp[i].dest_z    = CORR_Z_INI[i];
        esp[i].arm_angle = 0.0f;
        esp[i].sentado   = 0;
        esp[i].r = cores[i][0];
        esp[i].g = cores[i][1];
        esp[i].b = cores[i][2];
    }
}

// Move espectador idx em direção ao destino.
int moveEsp(int idx, float vel) {
    float dx   = esp[idx].dest_x - esp[idx].x;
    float dz   = esp[idx].dest_z - esp[idx].z;
    float dist = sqrtf(dx*dx + dz*dz);
    if (dist < vel) {
        esp[idx].x = esp[idx].dest_x;
        esp[idx].z = esp[idx].dest_z;
        return 1;
    }
    esp[idx].x += (dx / dist) * vel;
    esp[idx].z += (dz / dist) * vel;
    return 0;
}

// -----------------------------------------------------------------------
// CARREGA TEXTURA
// -----------------------------------------------------------------------
GLuint carregaTextura(const char* arquivo) {
    GLuint id = SOIL_load_OGL_texture(
        arquivo,
        SOIL_LOAD_AUTO,
        SOIL_CREATE_NEW_ID,
        SOIL_FLAG_INVERT_Y
    );
    if (id == 0)
        printf("Erro do SOIL: '%s'\n", SOIL_last_result());
    return id;
}

// -----------------------------------------------------------------------
// MÁQUINA DE ESTADOS DA ANIMAÇÃO
// -----------------------------------------------------------------------
void animaCena(int value) {
    int ok = 0;

    switch (estado_animacao) {

    // === ATO 1: CHEGADA ===

    case 0: // Caminham pelo corredor até a fileira
        for (int i = 0; i < 4; i++) {
            esp[i].dest_x = CORR_X[i];
            esp[i].dest_z = SEAT_Z + 0.5f;
        }
        {
            int chegou = 0;
            for (int i = 0; i < 4; i++) chegou += moveEsp(i, 0.12f);
            if (chegou == 4) estado_animacao = 1;
        }
        break;

    case 1: // Caminham horizontalmente até seus assentos
        for (int i = 0; i < 4; i++) {
            esp[i].dest_x = SEAT_X[i];
            esp[i].dest_z = SEAT_Z;
        }
        {
            int chegou = 0;
            for (int i = 0; i < 4; i++) chegou += moveEsp(i, 0.07f);
            if (chegou == 4) {
                for (int i = 0; i < 4; i++) esp[i].sentado = 1;
                estado_animacao = 2;
            }
        }
        break;

    // === ATO 2: SESSÃO COMEÇA ===

    case 2: // Apaga as luzes
        intensidade_luz -= 0.012f;
        if (intensidade_luz <= 0.12f) {
            intensidade_luz = 0.12f;
            estado_animacao = 3;
        }
        break;

    case 3: // Abre a cortina
        abertura_cortina += 0.03f;
        if (abertura_cortina >= 4.5f) {
            abertura_cortina = 4.5f;
            estado_animacao = 4;
        }
        break;

    case 4: // Zoom in suave
        zoom += 0.05f;
        if (zoom >= -8.0f) {
            zoom = -8.0f;
            estado_animacao = 5;
            timer_pausa = 0;
        }
        break;

    // === ATO 3: DURANTE O FILME ===

    case 5: // Pausa assistindo
        timer_pausa++;
        if (timer_pausa > 90) {
            // Esp. 3 se levanta para buscar pipoca
            esp[3].sentado = 0;
            esp[3].dest_x  = CORR_X[3];
            esp[3].dest_z  = SEAT_Z;
            estado_animacao = 6;
        }
        break;

    case 6: // Esp. 3 vai ao corredor lateral
        ok = moveEsp(3, 0.09f);
        if (ok) {
            esp[3].dest_z = 8.0f; // vai ao fundo
            estado_animacao = 61;
        }
        break;

    case 61: // Esp. 3 caminha até o fundo (busca pipoca)
        ok = moveEsp(3, 0.12f);
        if (ok) {
            tem_pipoca = 1;
            pipoca_x = esp[3].x;
            pipoca_z = esp[3].z;
            // Volta para o corredor na altura do assento
            esp[3].dest_z = SEAT_Z + 0.5f;
            esp[3].dest_x = CORR_X[3];
            estado_animacao = 7;
        }
        break;

    case 7: // Esp. 3 voltando (fase 1 - corredor)
        pipoca_x = esp[3].x;
        pipoca_z = esp[3].z;
        ok = moveEsp(3, 0.11f);
        if (ok) {
            esp[3].dest_x = SEAT_X[3];
            esp[3].dest_z = SEAT_Z;
            estado_animacao = 71;
        }
        break;

    case 71: // Esp. 3 entrando no assento com pipoca
        pipoca_x = esp[3].x;
        pipoca_z = esp[3].z;
        ok = moveEsp(3, 0.08f);
        if (ok) {
            esp[3].sentado = 1;
            pipoca_x = SEAT_X[3];
            pipoca_z = SEAT_Z;
            timer_pausa = 0;
            estado_animacao = 8;
        }
        break;

    case 8: // Esp. 1 e 2 reagem a uma cena (braços levantam e abaixam)
        timer_pausa++;
        {
            float alvo = 0.0f;
            if (timer_pausa < 35)       alvo = (timer_pausa / 35.0f) * 65.0f;
            else if (timer_pausa < 70)  alvo = 65.0f;
            else                        alvo = 65.0f - ((timer_pausa - 70) / 35.0f) * 65.0f;
            if (alvo < 0.0f) alvo = 0.0f;
            esp[1].arm_angle = alvo;
            esp[2].arm_angle = alvo;
        }
        if (timer_pausa > 110) {
            esp[1].arm_angle = 0.0f;
            esp[2].arm_angle = 0.0f;
            timer_pausa = 0;
            estado_animacao = 9;
        }
        break;

    case 9: // Pausa final assistindo
        timer_pausa++;
        if (timer_pausa > 70) estado_animacao = 10;
        break;

    // === ATO 4: FIM DO FILME ===

    case 10: // Cortina fecha
        abertura_cortina -= 0.03f;
        if (abertura_cortina <= 0.0f) {
            abertura_cortina = 0.0f;
            estado_animacao = 11;
        }
        break;

    case 11: // Luzes acendem
        intensidade_luz += 0.012f;
        if (intensidade_luz >= 1.0f) {
            intensidade_luz = 1.0f;
            estado_animacao = 12;
        }
        break;

    case 12: // Espectadores se levantam + zoom recua
        for (int i = 0; i < 4; i++) esp[i].sentado = 0;
        tem_pipoca = 0;
        zoom -= 0.04f;
        if (zoom <= -15.0f) {
            zoom = -15.0f;
            for (int i = 0; i < 4; i++) {
                esp[i].dest_x = CORR_X[i];
                esp[i].dest_z = SEAT_Z;
            }
            estado_animacao = 13;
        }
        break;

    case 13: // Espectadores saem pelos corredores
        for (int i = 0; i < 4; i++) {
            esp[i].dest_x = CORR_X[i];
            esp[i].dest_z = CORR_Z_INI[i];
        }
        {
            int chegou = 0;
            for (int i = 0; i < 4; i++) chegou += moveEsp(i, 0.10f);
            if (chegou == 4) estado_animacao = 14;
        }
        break;

    case 14: // Fim — ESPAÇO reinicia
        break;
    }

    glutPostRedisplay();
    glutTimerFunc(33, animaCena, 1);
}

// -----------------------------------------------------------------------
// INIT
// -----------------------------------------------------------------------
void init(void) {
    glClearColor(0.02, 0.02, 0.02, 0.0);
    glEnable(GL_DEPTH_TEST);
    idTextura = carregaTextura("cartaz.jpg");
    glEnable(GL_NORMALIZE);

    GLfloat luz_ambiente[] = { 0.02, 0.02, 0.02, 1.0 };
    GLfloat luz_especular[] = { 0.5, 0.4, 0.1, 1.0 };

    glLightfv(GL_LIGHT0, GL_AMBIENT,  luz_ambiente);
    glLightfv(GL_LIGHT0, GL_SPECULAR, luz_especular);
    glLightf (GL_LIGHT0, GL_CONSTANT_ATTENUATION, 1.0);
    glLightf (GL_LIGHT0, GL_LINEAR_ATTENUATION,   0.05);

    glLightfv(GL_LIGHT1, GL_AMBIENT,  luz_ambiente);
    glLightfv(GL_LIGHT1, GL_SPECULAR, luz_especular);
    glLightf (GL_LIGHT1, GL_CONSTANT_ATTENUATION, 1.0);
    glLightf (GL_LIGHT1, GL_LINEAR_ATTENUATION,   0.05);

    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glEnable(GL_LIGHT1);
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT, GL_AMBIENT_AND_DIFFUSE);

    GLfloat mat_especular[] = { 0.1, 0.1, 0.1, 1.0 };
    GLfloat mat_brilho[]    = { 10.0 };
    glMaterialfv(GL_FRONT, GL_SPECULAR,   mat_especular);
    glMaterialfv(GL_FRONT, GL_SHININESS,  mat_brilho);

    initEspectadores();
}

// -----------------------------------------------------------------------
// POLTRONA (igual ao original)
// -----------------------------------------------------------------------
void desenhaPoltrona(float x, float z) {
    glPushMatrix();
    glTranslatef(x, 0.5, z);

    glColor3f(0.4, 0.0, 0.0);
    glPushMatrix(); glScalef(0.8, 0.2, 0.8); glutSolidCube(1.0); glPopMatrix();
    glPushMatrix(); glTranslatef(0.0, 0.4, 0.35); glScalef(0.8, 0.8, 0.2); glutSolidCube(1.0); glPopMatrix();

    glColor3f(0.15, 0.15, 0.15);
    glPushMatrix(); glTranslatef(-0.45, 0.2, 0.0); glScalef(0.1, 0.4, 0.7); glutSolidCube(1.0); glPopMatrix();
    glPushMatrix(); glTranslatef( 0.45, 0.2, 0.0); glScalef(0.1, 0.4, 0.7); glutSolidCube(1.0); glPopMatrix();

    glPopMatrix();
}

// -----------------------------------------------------------------------
// PIPOCA
// -----------------------------------------------------------------------
void desenhaPipoca(float x, float z) {
    glPushMatrix();
    glTranslatef(x, 0.85f, z);
    // Balde
    glColor3f(0.9f, 0.1f, 0.1f);
    glPushMatrix(); glScalef(0.18f, 0.25f, 0.18f); glutSolidCube(1.0); glPopMatrix();
    // Topo (pipoca)
    glColor3f(1.0f, 1.0f, 0.85f);
    glPushMatrix(); glTranslatef(0, 0.16f, 0); glutSolidSphere(0.12f, 8, 8); glPopMatrix();
    glPopMatrix();
}

// -----------------------------------------------------------------------
// ESPECTADOR (com braços animáveis e offset para sentado)
// -----------------------------------------------------------------------
void desenhaEspectador(int idx) {
    Espectador *e = &esp[idx];

    glPushMatrix();
    // Quando sentado, desce o personagem para ficar "na poltrona"
    float y_off = e->sentado ? -0.55f : 0.0f;
    glTranslatef(e->x, y_off, e->z);

    // Corpo
    glColor3f(e->r, e->g, e->b);
    glPushMatrix();
    glTranslatef(0.0f, 1.0f, 0.0f);
    glScalef(0.5f, 1.2f, 0.3f);
    glutSolidCube(1.0);
    glPopMatrix();

    // Braço esquerdo
    glColor3f(e->r * 0.8f, e->g * 0.8f, e->b * 0.8f);
    glPushMatrix();
    glTranslatef(-0.32f, 1.05f, 0.0f);
    glRotatef(-e->arm_angle, 0.0f, 0.0f, 1.0f);
    glTranslatef(0.0f, -0.25f, 0.0f);
    glScalef(0.12f, 0.5f, 0.15f);
    glutSolidCube(1.0);
    glPopMatrix();

    // Braço direito
    glPushMatrix();
    glTranslatef(0.32f, 1.05f, 0.0f);
    glRotatef(e->arm_angle, 0.0f, 0.0f, 1.0f);
    glTranslatef(0.0f, -0.25f, 0.0f);
    glScalef(0.12f, 0.5f, 0.15f);
    glutSolidCube(1.0);
    glPopMatrix();

    // Cabeça
    glColor3f(0.8f, 0.6f, 0.5f);
    glPushMatrix();
    glTranslatef(0.0f, 1.8f, 0.0f);
    glutSolidSphere(0.25f, 16, 16);
    glPopMatrix();

    glPopMatrix();
}

// -----------------------------------------------------------------------
// DISPLAY
// -----------------------------------------------------------------------
void display(void) {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glLoadIdentity();

    glTranslatef(0.0, -2.0, zoom);
    glRotatef((GLfloat)rot, 0.0, 1.0, 0.0);

    // Luz dinâmica
    GLfloat luz_difusa_animada[] = {
        0.8f * intensidade_luz,
        0.7f * intensidade_luz,
        0.2f * intensidade_luz, 1.0f
    };
    glLightfv(GL_LIGHT0, GL_DIFFUSE, luz_difusa_animada);
    glLightfv(GL_LIGHT1, GL_DIFFUSE, luz_difusa_animada);

    /* TETO E CHÃO */
    glColor3f(0.1, 0.1, 0.1);
    glPushMatrix();
    glScalef(12.0, 0.1, 15.0);
    glutSolidCube(1.0);
    glPopMatrix();

    /* TELA DE CINEMA COM TEXTURA */
    glColor3f(1.0, 1.0, 1.0);
    glPushMatrix();
    glTranslatef(0.0, 4.0, -7.0);

    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, idTextura);

    glBegin(GL_QUADS);
        glNormal3f(0.0f, 0.0f, 1.0f);
        glTexCoord2f(0.0f, 0.0f); glVertex3f(-4.5f, -2.5f, 0.0f);
        glTexCoord2f(1.0f, 0.0f); glVertex3f( 4.5f, -2.5f, 0.0f);
        glTexCoord2f(1.0f, 1.0f); glVertex3f( 4.5f,  2.5f, 0.0f);
        glTexCoord2f(0.0f, 1.0f); glVertex3f(-4.5f,  2.5f, 0.0f);
    glEnd();

    glDisable(GL_TEXTURE_2D);
    glPopMatrix();

    /* CORTINA DO CINEMA */
    glColor3f(0.5, 0.0, 0.0);
    glPushMatrix();
    glTranslatef(0.0, 4.0, -6.9);

    glBegin(GL_QUADS); // Esquerda
        glNormal3f(0.0f, 0.0f, 1.0f);
        glVertex3f(-4.5f,            -2.5f, 0.0f);
        glVertex3f(-abertura_cortina,-2.5f, 0.0f);
        glVertex3f(-abertura_cortina, 2.5f, 0.0f);
        glVertex3f(-4.5f,             2.5f, 0.0f);
    glEnd();
    glBegin(GL_QUADS); // Direita
        glNormal3f(0.0f, 0.0f, 1.0f);
        glVertex3f( abertura_cortina,-2.5f, 0.0f);
        glVertex3f( 4.5f,           -2.5f, 0.0f);
        glVertex3f( 4.5f,            2.5f, 0.0f);
        glVertex3f( abertura_cortina, 2.5f, 0.0f);
    glEnd();
    glPopMatrix();

    /* ESPECTADORES */
    for (int i = 0; i < 4; i++)
        desenhaEspectador(i);

    /* PIPOCA */
    if (tem_pipoca)
        desenhaPipoca(pipoca_x, pipoca_z);

    /* CAIXAS DE SOM */
    glColor3f(0.2, 0.2, 0.2);
    for (float i = -5.0; i <= 5.0; i += 10.0) {
        glPushMatrix();
        glTranslatef(i, 4.0, -6.8);
        glScalef(0.6, 1.2, 0.4);
        glutSolidCube(1.0);
        glPopMatrix();

        glColor3f(0.0, 0.0, 0.0);
        glPushMatrix();
        glTranslatef(i, 4.0, -6.5);
        glutSolidSphere(0.25, 20, 20);
        glPopMatrix();
        glColor3f(0.2, 0.2, 0.2);
    }

    /* LÂMPADA 1 - ESQUERDA */
    glPushMatrix();
    glTranslatef(-5.8, 6.0, 0.0);
    GLfloat posicao_luz0[] = { 0.0, 0.0, 0.0, 1.0 };
    glLightfv(GL_LIGHT0, GL_POSITION, posicao_luz0);
    glDisable(GL_LIGHTING);
    glColor3f(1.0f * intensidade_luz, 0.9f * intensidade_luz, 0.2f * intensidade_luz);
    glRotatef(90, 1.0, 0.0, 0.0);
    glutSolidCone(0.4, 0.8, 16, 16);
    glEnable(GL_LIGHTING);
    glPopMatrix();

    /* LÂMPADA 2 - DIREITA */
    glPushMatrix();
    glTranslatef(5.8, 6.0, 0.0);
    GLfloat posicao_luz1[] = { 0.0, 0.0, 0.0, 1.0 };
    glLightfv(GL_LIGHT1, GL_POSITION, posicao_luz1);
    glDisable(GL_LIGHTING);
    glColor3f(1.0f * intensidade_luz, 0.9f * intensidade_luz, 0.2f * intensidade_luz);
    glRotatef(90, 1.0, 0.0, 0.0);
    glutSolidCone(0.4, 0.8, 16, 16);
    glEnable(GL_LIGHTING);
    glPopMatrix();

    /* POLTRONAS */
    for (float z = -3.0; z <= 5.0; z += 2.0) {
        for (float x = -4.0; x <= 4.0; x += 1.3) {
            desenhaPoltrona(x, z);
        }
    }

    /* PAREDES LATERAIS */
    glColor3f(0.05, 0.05, 0.1);
    glPushMatrix();
    glTranslatef(-6.0, 4.0, 0.0);
    glScalef(0.1, 8.0, 15.0);
    glutSolidCube(1.0);
    glPopMatrix();

    glPushMatrix();
    glTranslatef(6.0, 4.0, 0.0);
    glScalef(0.1, 8.0, 15.0);
    glutSolidCube(1.0);
    glPopMatrix();

    glutSwapBuffers();
}

// -----------------------------------------------------------------------
// RESHAPE
// -----------------------------------------------------------------------
void reshape(int w, int h) {
    glViewport(0, 0, (GLsizei)w, (GLsizei)h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(60.0, (GLfloat)w / (GLfloat)h, 1.0, 100.0);
    glMatrixMode(GL_MODELVIEW);
}

// -----------------------------------------------------------------------
// TECLADO
// -----------------------------------------------------------------------
void keyboard(unsigned char key, int x, int y) {
    switch (key) {
        case 'r': rot = (rot + 5) % 360; break;
        case 'R': rot = (rot - 5 + 360) % 360; break;
        case 'w': case '+': zoom += 0.5f; break;
        case 's': case '-': zoom -= 0.5f; break;
        // ESPAÇO reinicia a animação do zero
        case ' ':
            estado_animacao = 0;
            timer_pausa     = 0;
            zoom            = -15.0f;
            abertura_cortina = 0.0f;
            intensidade_luz  = 1.0f;
            tem_pipoca       = 0;
            initEspectadores();
            break;
        case 27: exit(0); break;
    }
    glutPostRedisplay();
}

// -----------------------------------------------------------------------
// MAIN
// -----------------------------------------------------------------------
int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(800, 600);
    glutCreateWindow("Projeto Final - Cinema OpenGL");
    init();

    glutTimerFunc(33, animaCena, 1);

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(keyboard);
    glutMainLoop();
    return 0;
}
