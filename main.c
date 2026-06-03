#include <GL/glut.h>
#include <stdlib.h>
#include <stdio.h>
#include <SOIL/SOIL.h>

// Davi Paiva Souza - 222481
// Antonio Carlos Rosendo da Silva - 174258

GLuint idTextura;
static int rot = 0;
static float zoom = -15.0f;

// --- VARIÁVEIS DA MÁQUINA DE ESTADOS DA ANIMAÇÃO ---
static float abertura_cortina = 0.0f; 
static float intensidade_luz = 1.0f; 

// NOVO: Posição dos espectadores nos corredores laterais
static float pos_z_pessoas = 12.0f; // Começam no fundo do cinema
static float pos_x_pessoa1 = -5.0f; // Pessoa 1 (Corredor Esquerdo)
static float pos_x_pessoa2 = 5.0f;  // Pessoa 2 (Corredor Direito)

// 0=Andando no corredor, 1=Indo pro assento, 2=Apagando luz, 3=Abrindo cortina, 4=Zoom in
static int estado_animacao = 0; 

GLuint carregaTextura(const char* arquivo) {
    GLuint id = SOIL_load_OGL_texture(
        arquivo,
        SOIL_LOAD_AUTO,
        SOIL_CREATE_NEW_ID,
        SOIL_FLAG_INVERT_Y
    );

    if (id == 0) {
        printf("Erro do SOIL: '%s'\n", SOIL_last_result());
    }
    return id;
}

// --- FUNÇÃO DO TIMER (ANIMAÇÃO SEQUENCIAL) ---
void animaCena(int value) {
    if (estado_animacao == 0) {
        // ETAPA 0: Pessoas andando pelos corredores laterais
        pos_z_pessoas -= 0.15f;
        if (pos_z_pessoas <= 1.0f) { 
            pos_z_pessoas = 1.0f;
            estado_animacao = 1; // Chegaram na fileira da frente
        }
    } 
    else if (estado_animacao == 1) {
        // ETAPA 1: Caminhando para o meio da fileira para sentar
        pos_x_pessoa1 += 0.05f; // Vem da esquerda pro meio (Aumenta o X)
        pos_x_pessoa2 -= 0.05f; // Vem da direita pro meio (Diminui o X)
        
        // Verifica se o boneco 1 chegou na poltrona dele
        if (pos_x_pessoa1 >= -2.6f) { 
            pos_x_pessoa1 = -2.6f;
            pos_x_pessoa2 =  2.6f;
            estado_animacao = 2; // Sentaram, pode apagar a luz
        }
    }
    else if (estado_animacao == 2) {
        // ETAPA 2: Apaga as luzes gradativamente
        intensidade_luz -= 0.015f;
        if (intensidade_luz <= 0.15f) { 
            intensidade_luz = 0.15f;
            estado_animacao = 3; // Luz apagou, abre a cortina
        }
    } 
    else if (estado_animacao == 3) {
        // ETAPA 3: Abre a cortina
        abertura_cortina += 0.03f;
        if (abertura_cortina >= 4.5f) { 
            abertura_cortina = 4.5f;
            estado_animacao = 4; // Cortina abriu, inicia o zoom
        }
    }
    else if (estado_animacao == 4) {
        // ETAPA 4: Zoom in suave para assistir ao filme
        zoom += 0.05f;
        if (zoom >= -8.0f) { 
            zoom = -8.0f;
            estado_animacao = 5; // Fim definitivo
        }
    }
    
    glutPostRedisplay();
    glutTimerFunc(33, animaCena, 1);
}

void init(void) {
    glClearColor(0.02, 0.02, 0.02, 0.0);
    glEnable(GL_DEPTH_TEST);
    idTextura = carregaTextura("cartaz.jpg");
    glEnable(GL_NORMALIZE); 

    GLfloat luz_ambiente[] = { 0.02, 0.02, 0.02, 1.0 }; 
    GLfloat luz_especular[] = { 0.5, 0.4, 0.1, 1.0 };   

    glLightfv(GL_LIGHT0, GL_AMBIENT, luz_ambiente);
    glLightfv(GL_LIGHT0, GL_SPECULAR, luz_especular);
    glLightf(GL_LIGHT0, GL_CONSTANT_ATTENUATION, 1.0);
    glLightf(GL_LIGHT0, GL_LINEAR_ATTENUATION, 0.05);

    glLightfv(GL_LIGHT1, GL_AMBIENT, luz_ambiente);
    glLightfv(GL_LIGHT1, GL_SPECULAR, luz_especular);
    glLightf(GL_LIGHT1, GL_CONSTANT_ATTENUATION, 1.0);
    glLightf(GL_LIGHT1, GL_LINEAR_ATTENUATION, 0.05);

    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glEnable(GL_LIGHT1);

    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT, GL_AMBIENT_AND_DIFFUSE);

    GLfloat mat_especular[] = { 0.1, 0.1, 0.1, 1.0 };
    GLfloat mat_brilho[] = { 10.0 };
    glMaterialfv(GL_FRONT, GL_SPECULAR, mat_especular);
    glMaterialfv(GL_FRONT, GL_SHININESS, mat_brilho);
}

void desenhaPoltrona(float x, float z) {
    glPushMatrix();
    glTranslatef(x, 0.5, z);
    
    glColor3f(0.4, 0.0, 0.0);
    glPushMatrix();
    glScalef(0.8, 0.2, 0.8);
    glutSolidCube(1.0);
    glPopMatrix();
    
    glPushMatrix();
    glTranslatef(0.0, 0.4, 0.35);
    glScalef(0.8, 0.8, 0.2);
    glutSolidCube(1.0);
    glPopMatrix();

    glColor3f(0.15, 0.15, 0.15);
    glPushMatrix();
    glTranslatef(-0.45, 0.2, 0.0);
    glScalef(0.1, 0.4, 0.7);
    glutSolidCube(1.0);
    glPopMatrix();

    glPushMatrix();
    glTranslatef(0.45, 0.2, 0.0);
    glScalef(0.1, 0.4, 0.7);
    glutSolidCube(1.0);
    glPopMatrix();

    glPopMatrix();
}

// Função auxiliar para desenhar a pessoa
void desenhaPessoa(float r, float g, float b) {
    // Corpo (Cubo esticado)
    glColor3f(r, g, b); 
    glPushMatrix();
    glTranslatef(0.0, 1.0, 0.0);
    glScalef(0.5, 1.2, 0.3);
    glutSolidCube(1.0);
    glPopMatrix();

    // Cabeça (Esfera)
    glColor3f(0.8, 0.6, 0.5); // Cor de pele neutra
    glPushMatrix();
    glTranslatef(0.0, 1.8, 0.0);
    glutSolidSphere(0.25, 16, 16);
    glPopMatrix();
}

void display(void) {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glLoadIdentity();
    
    glTranslatef(0.0, -2.0, zoom);
    glRotatef((GLfloat)rot, 0.0, 1.0, 0.0);

    // Atualiza a força da luz 
    GLfloat luz_difusa_animada[] = { 0.8f * intensidade_luz, 0.7f * intensidade_luz, 0.2f * intensidade_luz, 1.0f };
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
        glVertex3f(-4.5f, -2.5f, 0.0f); 
        glVertex3f(-abertura_cortina, -2.5f, 0.0f); 
        glVertex3f(-abertura_cortina,  2.5f, 0.0f); 
        glVertex3f(-4.5f,  2.5f, 0.0f); 
    glEnd();

    glBegin(GL_QUADS); // Direita
        glNormal3f(0.0f, 0.0f, 1.0f);
        glVertex3f(abertura_cortina, -2.5f, 0.0f); 
        glVertex3f(4.5f, -2.5f, 0.0f); 
        glVertex3f(4.5f,  2.5f, 0.0f); 
        glVertex3f(abertura_cortina,  2.5f, 0.0f); 
    glEnd();
    glPopMatrix();

    /* --- ESPECTADORES ANIMADOS --- */
    // Pessoa 1 (Corredor Esquerdo - Camisa Verde)
    glPushMatrix();
    glTranslatef(pos_x_pessoa1, 0.0, pos_z_pessoas);
    desenhaPessoa(0.1, 0.5, 0.2); 
    glPopMatrix();

    // Pessoa 2 (Corredor Direito - Camisa Azul Escura)
    glPushMatrix();
    glTranslatef(pos_x_pessoa2, 0.0, pos_z_pessoas);
    desenhaPessoa(0.1, 0.2, 0.5); 
    glPopMatrix();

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

void reshape(int w, int h) {
    glViewport(0, 0, (GLsizei)w, (GLsizei)h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(60.0, (GLfloat)w / (GLfloat)h, 1.0, 100.0);
    glMatrixMode(GL_MODELVIEW);
}

void keyboard(unsigned char key, int x, int y) {
    switch (key) {
        case 'r': rot = (rot + 5) % 360; break;
        case 'R': rot = (rot - 5) % 360; break;
        case 'w': case '+': zoom += 0.5f; break;
        case 's': case '-': zoom -= 0.5f; break;
        case 27: exit(0); break;
    }
    glutPostRedisplay();
}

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