#include <QtWidgets>
#include "datos.hpp"

struct Cancelado {};

class GraficaVentas : public QDialog {
public:
    GraficaVentas(const Sistema& s, QWidget* padre) : QDialog(padre), meses(Reporte::porMes(s)) {
        setWindowTitle("Gráfica de Ventas (Agosto - Noviembre) - TERRASOFT");
        setAttribute(Qt::WA_DeleteOnClose);
        resize(860, 520);
    }
protected:
    void paintEvent(QPaintEvent*) override {
        QPainter g(this);
        g.setRenderHint(QPainter::Antialiasing);
        g.fillRect(rect(), QColor(18, 20, 24));
        const int izq = 130, sup = 80, w = width() - izq - 60, h = height() - sup - 80;
        double mayor = 0;
        for (const auto& m : meses) mayor = std::max(mayor, m.total);
        if (mayor <= 0) mayor = 1000000;
        g.setPen(QColor(236, 240, 245));
        g.drawText(QRect(0, 15, width(), 40), Qt::AlignCenter, "Ventas por Mes (Agosto - Noviembre) - TERRASOFT");
        for (int i = 0; i <= 5; i++) {
            int y = sup + h - i * h / 5;
            g.setPen(QColor(45, 52, 64));
            g.drawLine(izq, y, izq + w, y);
            g.setPen(QColor(156, 166, 180));
            g.drawText(QRect(0, y - 10, izq - 12, 20), Qt::AlignRight | Qt::AlignVCenter, pesos(mayor / 5 * i));
        }
        const int col = w / 4, ancho = std::min(90, col / 2);
        for (int i = 0; i < 4; i++) {
            int alto = int(meses[i].total / mayor * h);
            int x = izq + i * col + (col - ancho) / 2, y = sup + h - alto;
            QLinearGradient grad(x, y, x, sup + h);
            grad.setColorAt(0, QColor(56, 189, 248));
            grad.setColorAt(1, QColor(37, 99, 235));
            g.setPen(Qt::NoPen);
            g.setBrush(grad);
            g.drawRoundedRect(x, y, ancho, alto, 5, 5);
            g.setPen(QColor(52, 211, 153));
            g.drawText(QRect(x - 40, y - 24, ancho + 80, 20), Qt::AlignCenter, pesos(meses[i].total));
            g.setPen(QColor(236, 240, 245));
            g.drawText(QRect(x - 40, sup + h + 8, ancho + 80, 20), Qt::AlignCenter, Reporte::MESES[i]);
        }
    }
private:
    std::vector<Reporte::Mes> meses;
};

class TerrasoftApp : public QWidget {
public:
    TerrasoftApp() {
        setWindowTitle("TERRASOFT - Sistema de Gestión Inmobiliaria");
        auto* raiz = new QVBoxLayout(this);

        auto* barra = new QHBoxLayout;
        barra->addWidget(etiqueta("TERRASOFT", "logo"));
        barra->addStretch();
        barra->addWidget(boton("GUARDAR DATOS (Ctrl+G)", [this] { guardar(); }, "Ctrl+G"));
        raiz->addLayout(barra);
        raiz->addWidget(etiqueta("GESTIÓN Y COMPRAVENTA DE TERRENOS", "titulo"), 0, Qt::AlignCenter);
        raiz->addWidget(etiqueta("Plataforma centralizada para el registro, valoración por estrato y "
                                 "comercialización de predios en Cartagena, Bolívar."), 0, Qt::AlignCenter);
        resumen = etiqueta("", "resumen");
        raiz->addWidget(resumen, 0, Qt::AlignCenter);

        auto* modulos = new QHBoxLayout;
        modulos->addWidget(caja("1. GESTIÓN DE USUARIOS",
            "Registra compradores y propietarios validando cédula (6-12 dígitos) o consulta el listado con sus saldos.",
            {boton("REGISTRAR (Ctrl+N)", [this] { registrarPersona(); }, "Ctrl+N"),
             boton("LISTAR (Ctrl+L)", [this] { listarPersonas(); }, "Ctrl+L")}));
        modulos->addWidget(caja("2. REGISTRO DE TERRENOS",
            "Publica predios con ubicación, área en m², cálculo automático según estrato (1 al 6) y foto JPG.",
            {boton("REGISTRAR TERRENO (Ctrl+T)", [this] { registrarTerreno(); }, "Ctrl+T")}));
        modulos->addWidget(caja("3. COMPRAVENTA Y OFERTAS",
            "Verifica fondos, tarjeta y CVV, y permite negociar ofertas antes de transferir el predio.",
            {boton("COMPRAR TERRENO (Ctrl+B)", [this] { comprarTerreno(); }, "Ctrl+B")}));
        raiz->addLayout(modulos);

        salida = new QPlainTextEdit("Sistema listo en modo oscuro.");
        salida->setReadOnly(true);
        salida->setLineWrapMode(QPlainTextEdit::NoWrap);
        salida->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));

        tabla = new QTableWidget(0, 7);
        tabla->setHorizontalHeaderLabels({"ID", "Ubicación", "Estrato", "m²", "Precio", "Propietario", "En venta"});
        tabla->setEditTriggers(QAbstractItemView::NoEditTriggers);
        tabla->setSelectionBehavior(QAbstractItemView::SelectRows);
        tabla->setSelectionMode(QAbstractItemView::SingleSelection);
        tabla->setContextMenuPolicy(Qt::ActionsContextMenu);
        auto* ver = new QAction("Ver fotografía del predio", tabla);
        auto* alternar = new QAction("Cambiar estado (En venta / Retirado)", tabla);
        tabla->addAction(ver);
        tabla->addAction(alternar);
        connect(ver, &QAction::triggered, this, [this] { intentar([this] { mostrarImagen(); }); });
        connect(alternar, &QAction::triggered, this, [this] { intentar([this] { alternarVenta(); }); });
        connect(tabla, &QTableWidget::cellDoubleClicked, this, [this] { intentar([this] { mostrarImagen(); }); });

        auto* abajo = new QGridLayout;
        abajo->addWidget(caja("REPORTES Y ESTADÍSTICAS", "Tip: doble clic en una fila para ver la foto, o clic derecho.",
            {boton("Historial Completo", [this] { salida->setPlainText(Reporte::historialCompleto(sis)); }),
             boton("Reporte Ago-Nov", [this] { salida->setPlainText(Reporte::ventas(sis)); }),
             boton("Ver Gráfica", [this] { (new GraficaVentas(sis, this))->show(); })}), 0, 0);
        abajo->addWidget(salida, 0, 1);
        abajo->addWidget(caja("SOBRE TERRASOFT",
            "Proyecto de Aula - Tecnología en Desarrollo de Software, Fundación Universitaria Tecnológico "
            "Comfenalco (Cartagena, Bolívar). Diseñado para eliminar la informalidad en la compra y venta de lotes, "
            "garantizando trazabilidad de propietarios, precios por estrato y persistencia de transacciones.", {}), 1, 0);
        abajo->addWidget(tabla, 1, 1);
        abajo->setColumnStretch(0, 1);
        abajo->setColumnStretch(1, 1);
        raiz->addLayout(abajo, 1);

        intentar([this] {
            Almacenamiento::cargar(sis);
            cargaOk = true;
        });
    }

protected:
    void closeEvent(QCloseEvent* e) override {
        if (cargaOk) intentar([this] { guardar(); });
        e->accept();
    }

private:
    Sistema sis;
    bool cargaOk = false;
    QLabel* resumen;
    QPlainTextEdit* salida;
    QTableWidget* tabla;

    static QLabel* etiqueta(const QString& t, const char* nombre = "") {
        auto* l = new QLabel(t);
        l->setObjectName(nombre);
        l->setWordWrap(QString(nombre).isEmpty() && t.size() < 60);
        return l;
    }
    template <class F> QPushButton* boton(const QString& t, F f, const char* atajo = "") {
        auto* b = new QPushButton(t);
        b->setShortcut(QKeySequence(atajo));
        b->setAutoDefault(false);
        connect(b, &QPushButton::clicked, this, [this, f] { intentar(f); });
        return b;
    }
    static QGroupBox* caja(const QString& titulo, const QString& desc, const QList<QWidget*>& controles) {
        auto* g = new QGroupBox(titulo);
        auto* v = new QVBoxLayout(g);
        auto* d = new QLabel(desc);
        d->setWordWrap(true);
        v->addWidget(d);
        v->addStretch();
        auto* h = new QHBoxLayout;
        for (auto* c : controles) h->addWidget(c);
        v->addLayout(h);
        return g;
    }
    template <class F> void intentar(F f) {
        try {
            f();
        } catch (const Cancelado&) {
        } catch (const std::exception& e) {
            QMessageBox::critical(this, "Error", QString::fromUtf8(e.what()));
        }
        refrescar();
    }
    void refrescar() {
        tabla->setRowCount(0);
        int enVenta = 0;
        for (const auto& [id, t] : sis.terrenos) {
            const QStringList celdas{QString::number(id), t.getUbicacion(), QString::number(t.getEstrato()),
                QString::number(t.getMetros()), pesos(t.getPrecio()), t.getPropietario()->getNombre(),
                t.isEnVenta() ? "Sí" : "No"};
            int fila = tabla->rowCount();
            tabla->insertRow(fila);
            for (int c = 0; c < celdas.size(); c++) tabla->setItem(fila, c, new QTableWidgetItem(celdas[c]));
            enVenta += t.isEnVenta();
        }
        resumen->setText(QString("Estado actual: %1 Personas registradas | %2 Terrenos (%3 en venta) | %4 Transacciones")
            .arg(sis.personas.size()).arg(sis.terrenos.size()).arg(enVenta).arg(sis.historial.size()));
    }

    QString pedir(const QString& msg) {
        bool ok;
        QString r = QInputDialog::getText(this, "TERRASOFT", msg, QLineEdit::Normal, "", &ok);
        if (!ok) throw Cancelado{};
        return r.trimmed();
    }
    int elegir(const QString& msg, const QStringList& opciones) {
        bool ok;
        QString r = QInputDialog::getItem(this, "TERRASOFT", msg, opciones, 0, false, &ok);
        if (!ok) throw Cancelado{};
        return opciones.indexOf(r);
    }
    bool confirmar(const QString& msg) {
        return QMessageBox::question(this, "Confirmar", msg) == QMessageBox::Yes;
    }
    PersonaPtr seleccionarPersona(const QString& msg) {
        exigir(!sis.personas.empty(), "No hay personas registradas en el sistema.");
        QStringList ops;
        for (const auto& p : sis.personas) ops << p->toString();
        return sis.personas[elegir(msg, ops)];
    }

    void guardar() {
        exigir(cargaOk, "La carga de datos falló: no se guarda para no sobrescribir los archivos.");
        Almacenamiento::guardar(sis);
        salida->setPlainText("Todos los datos fueron guardados en la carpeta 'datos'.");
    }
    void registrarPersona() {
        QString cc = pedir("Cédula (6 a 12 dígitos):");
        exigir(!sis.buscarPersona(cc), "Ya existe una persona con esa cédula.");
        QString nombre = pedir("Nombre completo:");
        auto p = std::make_shared<Persona>(nombre, cc, aNumero(pedir("Saldo inicial ($COP):")));
        sis.personas.push_back(p);
        salida->setPlainText("Persona registrada exitosamente:\n" + p->toString());
    }
    void listarPersonas() {
        QString r = "--- LISTADO DE PERSONAS REGISTRADAS (" + QString::number(sis.personas.size()) + ") ---\n";
        double total = 0;
        auto* t = new QTableWidget(0, 4);
        t->setHorizontalHeaderLabels({"Cédula", "Nombre Completo", "Saldo Disponible", "Terrenos Propios"});
        t->setEditTriggers(QAbstractItemView::NoEditTriggers);
        for (const auto& p : sis.personas) {
            int propios = 0;
            for (const auto& par : sis.terrenos) propios += par.second.getPropietario() == p;
            const QStringList c{p->getCedula(), p->getNombre(), pesos(p->getSaldo()), QString::number(propios)};
            int fila = t->rowCount();
            t->insertRow(fila);
            for (int i = 0; i < 4; i++) t->setItem(fila, i, new QTableWidgetItem(c[i]));
            r += " • " + p->getNombre().leftJustified(25) + " | C.C: " + p->getCedula().leftJustified(12)
               + " | Saldo: " + pesos(p->getSaldo()) + "\n";
            total += p->getSaldo();
        }
        salida->setPlainText(r + "Capital total acumulado entre usuarios: " + pesos(total));
        QDialog d(this);
        d.setWindowTitle("TERRASOFT - Personas Registradas");
        d.resize(560, 260);
        t->resizeColumnsToContents();
        (new QVBoxLayout(&d))->addWidget(t);
        d.exec();
    }
    void registrarTerreno() {
        int id = aEntero(pedir("ID del terreno:"));
        exigir(!sis.terrenos.count(id), "Ya existe un terreno con ese ID.");
        QString ubicacion = pedir("Ubicación (Barrio / Sector en Cartagena):");
        int estrato = aEntero(pedir("Estrato (1-6):"));
        double metros = aNumero(pedir("Metros cuadrados (m²):"));
        Terreno t(id, ubicacion, estrato, metros, seleccionarPersona("Seleccione el propietario del terreno:"));
        if (!confirmar("Estrato " + QString::number(estrato) + " (" + pesos(Terreno::precioPorMetro(estrato))
                       + " / m²)\nPrecio total calculado: " + pesos(t.getPrecio()) + "\n¿Confirmar el registro?"))
            return;
        t.setImagenPath(QFileDialog::getOpenFileName(this, "Seleccione una imagen JPG", "", "Imágenes JPG (*.jpg *.jpeg)"));
        sis.terrenos.emplace(id, t);
        salida->setPlainText("Terreno registrado exitosamente:\n" + t.toString());
    }
    void comprarTerreno() {
        PersonaPtr comprador = seleccionarPersona("Seleccione el comprador:");
        QStringList ops;
        std::vector<int> ids;
        for (const auto& [id, t] : sis.terrenos)
            if (t.isEnVenta()) {
                ops << t.toString();
                ids.push_back(id);
            }
        exigir(!ids.empty(), "No hay terrenos disponibles para la venta.");
        Terreno& t = sis.terrenos.at(ids[elegir("Seleccione el terreno a comprar:", ops)]);
        QString tarjeta = pedir("Número de tarjeta (16-20 dígitos):");
        QString cvv = pedir("CVV (3 dígitos):");
        QDate fecha = QDate::fromString(pedir("Fecha de transacción (dd/MM/aaaa):"), "dd/MM/yyyy");
        exigir(fecha.isValid(), "Fecha inválida. Use el formato dd/MM/aaaa.");
        QString oferta = pedir("Precio base: " + pesos(t.getPrecio())
                               + "\nIngrese oferta negociada (vacío para pagar precio base):");
        double precio = oferta.isEmpty() ? t.getPrecio() : aNumero(oferta);
        if (!confirmar("Comprador: " + comprador->getNombre() + "\nTerreno #" + QString::number(t.getId()) + ": "
                       + t.getUbicacion() + "\nMonto final: " + pesos(precio) + "\n¿Confirmar compra?"))
            return;
        CompraT::comprar(sis, t, comprador, tarjeta, cvv, precio, fecha.toString(Qt::ISODate) + "T00:00");
        if (confirmar("¿Desea retirar el terreno de la venta tras la compra?")) t.setEnVenta(false);
        salida->setPlainText("¡Compra exitosa!\nMonto pagado: " + pesos(precio) + "\nNuevo propietario: "
                             + comprador->getNombre() + "\nSaldo restante: " + pesos(comprador->getSaldo()));
    }
    Terreno* seleccionado() {
        int fila = tabla->currentRow();
        return fila < 0 ? nullptr : &sis.terrenos.at(tabla->item(fila, 0)->text().toInt());
    }
    void alternarVenta() {
        if (Terreno* t = seleccionado()) {
            t->setEnVenta(!t->isEnVenta());
            salida->setPlainText("Estado actualizado: Terreno #" + QString::number(t->getId())
                                 + (t->isEnVenta() ? " ahora está EN VENTA." : " RETIRADO de la venta."));
        }
    }
    void mostrarImagen() {
        Terreno* t = seleccionado();
        if (!t) return;
        QPixmap foto(t->getImagenPath());
        exigir(!foto.isNull(), "Este terreno no tiene una imagen JPG disponible.");
        QMessageBox m(this);
        m.setWindowTitle("Terreno #" + QString::number(t->getId()) + " - " + t->getUbicacion());
        m.setIconPixmap(foto.scaled(520, 350, Qt::IgnoreAspectRatio, Qt::SmoothTransformation));
        m.exec();
    }
};

static bool login() {
    Administrador admin;
    for (int intento = 1; intento <= 3; intento++) {
        QDialog d;
        d.setWindowTitle("TERRASOFT - Control de Acceso");
        auto* f = new QFormLayout(&d);
        auto* usuario = new QLineEdit;
        auto* clave = new QLineEdit;
        clave->setEchoMode(QLineEdit::Password);
        f->addRow(new QLabel("Bienvenido a TERRASOFT (intento " + QString::number(intento) + " de 3)"));
        f->addRow("Usuario:", usuario);
        f->addRow("Contraseña:", clave);
        auto* botones = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
        f->addRow(botones);
        QObject::connect(botones, &QDialogButtonBox::accepted, &d, &QDialog::accept);
        QObject::connect(botones, &QDialogButtonBox::rejected, &d, &QDialog::reject);
        if (d.exec() != QDialog::Accepted) return false;
        if (admin.autenticar(usuario->text().trimmed(), clave->text())) return true;
        QMessageBox::warning(nullptr, "Acceso Denegado",
            "Usuario o contraseña incorrectos. Le quedan " + QString::number(3 - intento) + " intento(s).");
    }
    return false;
}

int main(int argc, char** argv) {
    QApplication app(argc, argv);
    app.setStyle("Fusion");
    app.setStyleSheet(R"(
        QWidget { background:#121418; color:#ecf0f5; font-size:13px; }
        QGroupBox { background:#1c2026; border:1px solid #373e4a; border-radius:6px; margin-top:18px; padding:12px; }
        QGroupBox::title { subcontrol-origin:margin; left:10px; color:#38bdf8; font-weight:bold; }
        QGroupBox QLabel { background:#1c2026; color:#9ca6b4; }
        QPushButton { background:#242931; border:1px solid #373e4a; border-radius:4px; padding:8px 12px; font-weight:bold; }
        QPushButton:hover { border-color:#38bdf8; }
        QLineEdit, QPlainTextEdit, QTableWidget, QComboBox { border:1px solid #373e4a; selection-background-color:#2563eb; }
        QPlainTextEdit { color:#34d399; }
        QHeaderView::section { background:#242931; color:#38bdf8; padding:4px; }
        #logo { color:#38bdf8; font-size:20px; font-weight:bold; }
        #titulo { font-size:28px; font-weight:bold; }
        #resumen { color:#34d399; font-weight:bold; }
    )");
    if (!login()) {
        QMessageBox::information(nullptr, "TERRASOFT", "Acceso denegado. Cerrando el sistema.");
        return 0;
    }
    TerrasoftApp ventana;
    ventana.resize(1080, 780);
    ventana.show();
    return app.exec();
}
