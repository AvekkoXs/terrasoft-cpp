#pragma once
#include <QtCore>
#include <algorithm>
#include <cmath>
#include <map>
#include <memory>
#include <stdexcept>
#include <vector>

inline void exigir(bool ok, const QString& msg) {
    if (!ok) throw std::invalid_argument(msg.toStdString());
}
inline bool coincide(const QString& s, const QString& re) {
    return QRegularExpression(QRegularExpression::anchoredPattern(re)).match(s).hasMatch();
}
inline QString pesos(double v) {
    return "$" + QLocale(QLocale::Spanish, QLocale::Colombia).toString(v, 'f', 0);
}
// ';' es el separador de los CSV, por eso no se permite en los textos
inline QString validarTexto(const QString& s, const QString& campo) {
    exigir(!s.trimmed().isEmpty(), campo + " no puede estar vacío.");
    exigir(!s.contains(';'), campo + " no puede contener ';'.");
    return s.trimmed();
}

class Usuario {
public:
    virtual ~Usuario() = default;
    const QString& getNombre() const { return nombre; }
    const QString& getCedula() const { return cedula; }
    virtual QString rol() const = 0;
    virtual QString toString() const { return rol() + ": " + nombre + " (C.C. " + cedula + ")"; }
protected:
    Usuario(const QString& n, const QString& c) : nombre(validarTexto(n, "El nombre")), cedula(c) {}
private:
    QString nombre, cedula;
};

class Persona : public Usuario {
public:
    Persona(const QString& n, const QString& c, double s) : Usuario(n, validarCedula(c)) { setSaldo(s); }
    double getSaldo() const { return saldo; }
    void setSaldo(double s) {
        exigir(s >= 0, "El saldo no puede ser negativo.");
        saldo = s;
    }
    QString rol() const override { return "Persona"; }
    QString toString() const override { return Usuario::toString() + " | Saldo: " + pesos(saldo); }
private:
    static QString validarCedula(const QString& c) {
        exigir(coincide(c.trimmed(), "\\d{6,12}"), "La cédula debe tener entre 6 y 12 dígitos.");
        return c.trimmed();
    }
    double saldo = 0;
};
using PersonaPtr = std::shared_ptr<Persona>;

class Administrador : public Usuario {
public:
    Administrador() : Usuario("Administrador", "admin") {}
    bool autenticar(const QString& u, const QString& c) const { return u == "admin" && c == "terrasoft2026"; }
    QString rol() const override { return "Administrador"; }
};

class Terreno {
public:
    Terreno(int id, const QString& ubicacion, int estrato, double metros, PersonaPtr dueno)
        : id(id), ubicacion(validarTexto(ubicacion, "La ubicación")), estrato(estrato),
          metros(metros), propietario(std::move(dueno)) {
        exigir(metros > 0, "Los metros cuadrados deben ser mayores a 0.");
        exigir(propietario != nullptr, "El propietario no puede ser nulo.");
        precio = precioPorMetro(estrato) * metros;
    }
    static double precioPorMetro(int estrato) {
        exigir(estrato >= 1 && estrato <= 6, "El estrato debe estar entre 1 y 6.");
        static const double tabla[] = {1000000, 1800000, 3250000, 4250000, 5000000, 7000000};
        return tabla[estrato - 1];
    }
    int getId() const { return id; }
    const QString& getUbicacion() const { return ubicacion; }
    int getEstrato() const { return estrato; }
    double getMetros() const { return metros; }
    double getPrecio() const { return precio; }
    const PersonaPtr& getPropietario() const { return propietario; }
    bool isEnVenta() const { return enVenta; }
    const QString& getImagenPath() const { return imagenPath; }
    void setEnVenta(bool v) { enVenta = v; }
    void setImagenPath(const QString& r) { imagenPath = r; }
    void setPropietario(PersonaPtr p) {
        exigir(p != nullptr, "El nuevo propietario no puede ser nulo.");
        propietario = std::move(p);
    }
    void setPrecio(double p) {
        exigir(p > 0, "El precio negociado debe ser mayor a 0.");
        precio = p;
    }
    QString toString() const {
        return "ID:" + QString::number(id) + " | Ubicacion:" + ubicacion + " | Estrato:" + QString::number(estrato)
             + " | Metros:" + QString::number(metros) + " | Precio:" + pesos(precio)
             + " | Dueno:" + propietario->getNombre() + " | C.C:" + propietario->getCedula()
             + " | Imagen: " + (imagenPath.isEmpty() ? QString("(sin imagen)") : imagenPath);
    }
private:
    int id;
    QString ubicacion;
    int estrato;
    double metros;
    double precio = 0;
    PersonaPtr propietario;
    bool enVenta = true;
    QString imagenPath;
};

struct Transaccion {
    int id;
    QString fecha;  // ISO: yyyy-MM-ddTHH:mm
    QString comprador, ccComprador, vendedor, ccVendedor;
    int idTerreno;
    QString ubicacion;
    double monto;

    int mes() const { return fecha.mid(5, 2).toInt(); }
    QString toString() const {
        return " Tx#" + QString::number(id) + " | " + QDate::fromString(fecha.left(10), Qt::ISODate).toString("dd/MM/yyyy")
             + " | Comprador: " + comprador + " (" + ccComprador + ") | Vendedor: " + vendedor + " (" + ccVendedor
             + ") | Terreno ID:" + QString::number(idTerreno) + " (" + ubicacion + ") | Monto: " + pesos(monto);
    }
};

struct Sistema {
    std::vector<PersonaPtr> personas;  // conserva el orden de registro
    std::map<int, Terreno> terrenos;   // ordenados por ID
    std::vector<Transaccion> historial;

    PersonaPtr buscarPersona(const QString& cc) const {
        for (const auto& p : personas)
            if (p->getCedula() == cc) return p;
        return nullptr;
    }
    int siguienteIdTx() const {
        int mayor = 0;
        for (const auto& t : historial) mayor = std::max(mayor, t.id);
        return mayor + 1;
    }
};

struct CompraT {
    // Valida todo ANTES de mover dinero
    static void comprar(Sistema& s, Terreno& t, const PersonaPtr& comprador, const QString& tarjeta,
                        const QString& cvv, double precio, const QString& fecha) {
        exigir(t.isEnVenta(), "El terreno no está en venta.");
        PersonaPtr vendedor = t.getPropietario();
        exigir(vendedor->getCedula() != comprador->getCedula(), "El comprador ya es el propietario de este terreno.");
        exigir(coincide(tarjeta, "\\d{16,20}"), "La tarjeta debe tener entre 16 y 20 dígitos.");
        exigir(coincide(cvv, "\\d{3}"), "El CVV debe tener exactamente 3 dígitos.");
        exigir(precio > 0, "El precio debe ser mayor a 0.");
        exigir(comprador->getSaldo() >= precio,
               "Saldo insuficiente. Saldo: " + pesos(comprador->getSaldo()) + " | Precio: " + pesos(precio));

        comprador->setSaldo(comprador->getSaldo() - precio);
        vendedor->setSaldo(vendedor->getSaldo() + precio);
        t.setPropietario(comprador);
        s.historial.push_back({s.siguienteIdTx(), fecha, comprador->getNombre(), comprador->getCedula(),
                               vendedor->getNombre(), vendedor->getCedula(), t.getId(), t.getUbicacion(), precio});
    }
};
