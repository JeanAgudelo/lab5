#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QGraphicsScene>
#include <QGraphicsView>
#include <QTimer>
#include <QSpinBox>
#include <QPushButton>
#include <QLabel>
#include <vector>

class Proyectil {
public:
    double x, y, vx, vy;
    double masa;
    bool activo;
    int jugador;

    Proyectil(double x, double y, double vx, double vy, int jug)
        : x(x), y(y), vx(vx), vy(vy), masa(2.0), activo(true), jugador(jug) {}

    void actualizar(double dt) {
        vy += 9.8 * dt;  // Gravedad normal para mayor alcance
        x += vx * dt;
        y += vy * dt;
    }

    double velocidad() {
        return sqrt(vx * vx + vy * vy);
    }
};

class Muro {
public:
    double x, y, ancho, alto;
    double resistencia, resistenciaMax;
    int jugador;

    Muro(double x, double y, double w, double h, double res, int jug)
        : x(x), y(y), ancho(w), alto(h), resistencia(res),
        resistenciaMax(res), jugador(jug) {}

    bool colisiona(double px, double py) {
        return px > x && px < x + ancho && py > y && py < y + alto;
    }

    void recibirDano(double dano) {
        resistencia -= dano;
        if (resistencia < 0) resistencia = 0;
    }

    bool destruido() {
        return resistencia <= 0;
    }
};

class Objetivo {
public:
    double x, y;
    double radio;
    bool vivo;
    int jugador;

    Objetivo(double x, double y, int jug)
        : x(x), y(y), radio(10), vivo(true), jugador(jug) {}

    bool colisiona(double px, double py) {
        double dx = px - x;
        double dy = py - (y - 10);  // Centro del monigote
        return sqrt(dx*dx + dy*dy) < 20;  // Radio más grande para el monigote
    }
};

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void lanzar();
    void actualizar();

private:
    QGraphicsScene *escena;
    QGraphicsView *vista;
    QTimer *timer;
    QSpinBox *spinAngulo;
    QSpinBox *spinVelocidad;
    QPushButton *btnLanzar;
    QLabel *lblTurno;
    QLabel *lblInfo;

    std::vector<Muro*> muros;
    Objetivo *objetivo1;
    Objetivo *objetivo2;
    Proyectil *proyectil;
    int turnoActual;
    bool animando;
    double restitution;
    double factorDano;

    void dibujar();
    void cambiarTurno();
    void verificarColisiones();
    void verificarGanador();
};

#endif
