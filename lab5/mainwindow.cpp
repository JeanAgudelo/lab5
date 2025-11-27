#include "mainwindow.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGraphicsRectItem>
#include <QGraphicsEllipseItem>
#include <QBrush>
#include <QPen>
#include <cmath>
#include <QMessageBox>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent), proyectil(nullptr), turnoActual(1),
    animando(false), restitution(0.6), factorDano(1.5)
{
    setWindowTitle("Juego de Estrategia Militar");

    QWidget *central = new QWidget(this);
    setCentralWidget(central);

    escena = new QGraphicsScene(0, 0, 800, 600, this);
    vista = new QGraphicsView(escena, this);
    vista->setFixedSize(810, 610);

    spinAngulo = new QSpinBox(this);
    spinAngulo->setRange(0, 90);
    spinAngulo->setValue(45);
    spinAngulo->setPrefix("Ángulo: ");
    spinAngulo->setSuffix("°");

    spinVelocidad = new QSpinBox(this);
    spinVelocidad->setRange(20, 100);
    spinVelocidad->setValue(60);
    spinVelocidad->setPrefix("Velocidad: ");

    btnLanzar = new QPushButton("🚀 Lanzar Proyectil", this);
    btnLanzar->setStyleSheet("font-size: 14px; padding: 8px;");
    connect(btnLanzar, &QPushButton::clicked, this, &MainWindow::lanzar);

    lblTurno = new QLabel("Turno: Jugador 1 (Azul)", this);
    lblTurno->setStyleSheet("font-size: 16px; font-weight: bold;");

    lblInfo = new QLabel("Destruye la estructura enemiga y alcanza el objetivo rival", this);

    QVBoxLayout *layoutPrincipal = new QVBoxLayout(central);
    layoutPrincipal->addWidget(vista);

    QHBoxLayout *layoutControles = new QHBoxLayout();
    layoutControles->addWidget(spinAngulo);
    layoutControles->addWidget(spinVelocidad);
    layoutControles->addWidget(btnLanzar);
    layoutControles->addStretch();
    layoutPrincipal->addLayout(layoutControles);

    QHBoxLayout *layoutInfo = new QHBoxLayout();
    layoutInfo->addWidget(lblTurno);
    layoutInfo->addStretch();
    layoutInfo->addWidget(lblInfo);
    layoutPrincipal->addLayout(layoutInfo);

    timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, &MainWindow::actualizar);

    // JUGADOR 1 (Izquierda) - Estructura según imagen
    // Muro izquierdo (200)
    muros.push_back(new Muro(30, 380, 60, 200, 200, 1));
    // Muro derecho (200)
    muros.push_back(new Muro(150, 380, 60, 200, 200, 1));
    // Techo (100)
    muros.push_back(new Muro(30, 340, 180, 40, 100, 1));

    // JUGADOR 2 (Derecha) - Estructura según imagen
    // Muro izquierdo (200)
    muros.push_back(new Muro(590, 380, 60, 200, 200, 2));
    // Muro derecho (200)
    muros.push_back(new Muro(710, 380, 60, 200, 200, 2));
    // Techo (100)
    muros.push_back(new Muro(590, 340, 180, 40, 100, 2));

    // Objetivos (rivales) dentro de sus estructuras en el centro
    objetivo1 = new Objetivo(120, 540, 1);  // Centro de estructura 1
    objetivo2 = new Objetivo(680, 540, 2);  // Centro de estructura 2

    dibujar();
}

MainWindow::~MainWindow()
{
    for (auto muro : muros) delete muro;
    delete objetivo1;
    delete objetivo2;
    if (proyectil) delete proyectil;
}

void MainWindow::dibujar()
{
    escena->clear();

    // Fondo cielo
    escena->setBackgroundBrush(QBrush(QColor(135, 206, 250)));

    // Suelo
    escena->addRect(0, 580, 800, 20, QPen(Qt::black), QBrush(QColor(34, 139, 34)));

    // Cañones arriba de las estructuras
    // Cañón Jugador 1 (sobre estructura izquierda)
    escena->addRect(90, 310, 40, 25, QPen(Qt::black, 2), QBrush(Qt::blue));
    auto lblCanon1 = escena->addText("J1");
    lblCanon1->setPos(100, 290);
    lblCanon1->setDefaultTextColor(Qt::blue);
    QFont font1 = lblCanon1->font();
    font1.setBold(true);
    font1.setPointSize(12);
    lblCanon1->setFont(font1);

    // Cañón Jugador 2 (sobre estructura derecha)
    escena->addRect(670, 310, 40, 25, QPen(Qt::black, 2), QBrush(Qt::red));
    auto lblCanon2 = escena->addText("J2");
    lblCanon2->setPos(680, 290);
    lblCanon2->setDefaultTextColor(Qt::red);
    QFont font2 = lblCanon2->font();
    font2.setBold(true);
    font2.setPointSize(12);
    lblCanon2->setFont(font2);

    // MUROS (estructura protectora)
    for (auto muro : muros) {
        if (!muro->destruido()) {
            QColor color = muro->jugador == 1 ? QColor(100, 150, 255) : QColor(255, 100, 100);
            double alpha = muro->resistencia / muro->resistenciaMax;
            color.setAlphaF(0.3 + 0.7 * alpha);

            escena->addRect(muro->x, muro->y, muro->ancho, muro->alto,
                            QPen(Qt::black, 2), QBrush(color));

            auto texto = escena->addText(QString::number((int)muro->resistencia));
            texto->setPos(muro->x + muro->ancho/2 - 10, muro->y + muro->alto/2 - 10);
            texto->setDefaultTextColor(Qt::white);
            QFont font = texto->font();
            font.setBold(true);
            texto->setFont(font);
        }
    }

    if (objetivo1->vivo) {
        // Cabeza
        escena->addEllipse(objetivo1->x - 8, objetivo1->y - 30, 16, 16,
                           QPen(Qt::black, 2), QBrush(Qt::white));
        // Cuerpo
        escena->addLine(objetivo1->x, objetivo1->y - 14, objetivo1->x, objetivo1->y + 10,
                        QPen(Qt::black, 2));
        // Brazos
        escena->addLine(objetivo1->x - 10, objetivo1->y - 5, objetivo1->x + 10, objetivo1->y - 5,
                        QPen(Qt::black, 2));
        // Piernas
        escena->addLine(objetivo1->x, objetivo1->y + 10, objetivo1->x - 8, objetivo1->y + 25,
                        QPen(Qt::black, 2));
        escena->addLine(objetivo1->x, objetivo1->y + 10, objetivo1->x + 8, objetivo1->y + 25,
                        QPen(Qt::black, 2));

        auto texto1 = escena->addText("Rival");
        texto1->setPos(objetivo1->x - 15, objetivo1->y + 25);
        texto1->setDefaultTextColor(Qt::blue);
        QFont font = texto1->font();
        font.setPointSize(8);
        font.setBold(true);
        texto1->setFont(font);
    }

    if (objetivo2->vivo) {
        // Cabeza
        escena->addEllipse(objetivo2->x - 8, objetivo2->y - 30, 16, 16,
                           QPen(Qt::black, 2), QBrush(Qt::white));
        // Cuerpo
        escena->addLine(objetivo2->x, objetivo2->y - 14, objetivo2->x, objetivo2->y + 10,
                        QPen(Qt::black, 2));
        // Brazos
        escena->addLine(objetivo2->x - 10, objetivo2->y - 5, objetivo2->x + 10, objetivo2->y - 5,
                        QPen(Qt::black, 2));
        // Piernas
        escena->addLine(objetivo2->x, objetivo2->y + 10, objetivo2->x - 8, objetivo2->y + 25,
                        QPen(Qt::black, 2));
        escena->addLine(objetivo2->x, objetivo2->y + 10, objetivo2->x + 8, objetivo2->y + 25,
                        QPen(Qt::black, 2));

        auto texto2 = escena->addText("Rival");
        texto2->setPos(objetivo2->x - 15, objetivo2->y + 25);
        texto2->setDefaultTextColor(Qt::red);
        QFont font = texto2->font();
        font.setPointSize(8);
        font.setBold(true);
        texto2->setFont(font);
    }

    if (proyectil && proyectil->activo) {
        QColor color = proyectil->jugador == 1 ? Qt::darkBlue : Qt::darkRed;
        escena->addEllipse(proyectil->x - 5, proyectil->y - 5, 10, 10,
                           QPen(Qt::yellow, 2), QBrush(color));
    }
}

void MainWindow::lanzar()
{
    if (animando) return;

    double angulo = spinAngulo->value() * M_PI / 180.0;
    double velocidad = spinVelocidad->value();

    double vx = velocidad * cos(angulo) * (turnoActual == 1 ? 1 : -1);
    double vy = -velocidad * sin(angulo);

    double startX = turnoActual == 1 ? 110 : 690;
    double startY = 320;

    if (proyectil) delete proyectil;
    proyectil = new Proyectil(startX, startY, vx, vy, turnoActual);

    animando = true;
    btnLanzar->setEnabled(false);
    timer->start(30);
}

void MainWindow::actualizar()
{
    if (!proyectil || !proyectil->activo) return;

    proyectil->actualizar(0.2);

    if (proyectil->x < 0 || proyectil->x > 800) {
        proyectil->vx *= -1;
    }

    if (proyectil->y < 0) {
        proyectil->vy *= -1;
    }

    if (proyectil->y >= 580) {
        proyectil->activo = false;
        timer->stop();
        animando = false;
        btnLanzar->setEnabled(true);
        cambiarTurno();
        dibujar();
        return;
    }

    verificarColisiones();

    dibujar();
}

void MainWindow::verificarColisiones()
{
    for (auto muro : muros) {
        if (!muro->destruido() && muro->colisiona(proyectil->x, proyectil->y)) {

            double velocidad = proyectil->velocidad();
            double momento = proyectil->masa * velocidad;
            double dano = factorDano * momento;

            if (muro->jugador != proyectil->jugador) {
                muro->recibirDano(dano);
            }

            double dx = abs(proyectil->x - (muro->x + muro->ancho/2));
            double dy = abs(proyectil->y - (muro->y + muro->alto/2));

            if (dx > dy) {
                proyectil->vx *= -restitution;
            } else {
                proyectil->vy *= -restitution;
            }

            return;
        }
    }

    if (objetivo1->vivo && objetivo1->colisiona(proyectil->x, proyectil->y)) {
        if (proyectil->jugador == 2) {  // Jugador 2 golpea objetivo 1
            objetivo1->vivo = false;
            proyectil->activo = false;
            timer->stop();
            animando = false;
            verificarGanador();
        }
    }

    if (objetivo2->vivo && objetivo2->colisiona(proyectil->x, proyectil->y)) {
        if (proyectil->jugador == 1) {  // Jugador 1 golpea objetivo 2
            objetivo2->vivo = false;
            proyectil->activo = false;
            timer->stop();
            animando = false;
            verificarGanador();
        }
    }
}

void MainWindow::cambiarTurno()
{
    turnoActual = (turnoActual == 1) ? 2 : 1;
    QString color = turnoActual == 1 ? "Azul" : "Rojo";
    lblTurno->setText("Turno: Jugador " + QString::number(turnoActual) +
                      " (" + color + ")");
}

void MainWindow::verificarGanador()
{
    if (!objetivo1->vivo) {
        QMessageBox::information(this, " Victoria",
                                 "¡JUGADOR 2 (ROJO) GANA!\n\nHa destruido al rival enemigo");
        btnLanzar->setEnabled(false);
    }

    if (!objetivo2->vivo) {
        QMessageBox::information(this, " Victoria",
                                 "¡JUGADOR 1 (AZUL) GANA!\n\nHa destruido al rival enemigo");
        btnLanzar->setEnabled(false);
    }

    dibujar();
}
