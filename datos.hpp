#pragma once
#include "modelo.hpp"

inline double aNumero(const QString& s) {
    bool ok;
    double v = s.trimmed().toDouble(&ok);
    exigir(ok && std::isfinite(v), "Debe ingresar un número válido.");
    return v;
}
inline int aEntero(const QString& s) {
    bool ok;
    int v = s.trimmed().toInt(&ok);
    exigir(ok, "Debe ingresar un número entero.");
    return v;
}

// Mismo formato CSV (separador ;) que la versión Java
namespace Almacenamiento {
    inline std::vector<QStringList> leer(const QString& nombre, int columnas) {
        std::vector<QStringList> filas;
        QFile f("datos/" + nombre);
        if (!f.exists()) return filas;
        exigir(f.open(QIODevice::ReadOnly), "No se pudo abrir " + nombre);
        for (const QString& l : QString::fromUtf8(f.readAll()).remove('\r').split('\n')) {
            if (l.trimmed().isEmpty()) continue;
            QStringList c = l.split(';');
            exigir(c.size() >= columnas, "Línea incompleta en " + nombre);
            filas.push_back(c);
        }
        return filas;
    }
    inline void escribir(const QString& nombre, const QStringList& lineas) {
        QSaveFile f("datos/" + nombre);
        exigir(f.open(QIODevice::WriteOnly), "No se pudo escribir " + nombre);
        for (const QString& l : lineas) f.write((l + "\n").toUtf8());
        exigir(f.commit(), "No se pudo guardar " + nombre);
    }
    inline QString num(double v) { return QString::number(v, 'g', 17); }

    inline void guardar(const Sistema& s) {
        exigir(QDir().mkpath("datos"), "No se pudo crear la carpeta datos.");
        QStringList l;
        for (const auto& p : s.personas)
            l << QStringList{p->getNombre(), p->getCedula(), num(p->getSaldo())}.join(';');
        escribir("personas.csv", l);
        l.clear();
        for (const auto& [id, t] : s.terrenos)
            l << QStringList{QString::number(id), t.getUbicacion(), QString::number(t.getEstrato()),
                             num(t.getMetros()), num(t.getPrecio()), t.getPropietario()->getCedula(),
                             t.isEnVenta() ? "true" : "false", t.getImagenPath()}.join(';');
        escribir("terrenos.csv", l);
        l.clear();
        for (const auto& x : s.historial)
            l << QStringList{QString::number(x.id), x.fecha, x.comprador, x.ccComprador, x.vendedor,
                             x.ccVendedor, QString::number(x.idTerreno), x.ubicacion, num(x.monto)}.join(';');
        escribir("transacciones.csv", l);
    }

    inline void cargar(Sistema& s) {
        for (const auto& c : leer("personas.csv", 3))
            s.personas.push_back(std::make_shared<Persona>(c[0], c[1], aNumero(c[2])));
        for (const auto& c : leer("terrenos.csv", 8)) {
            Terreno t(aEntero(c[0]), c[1], aEntero(c[2]), aNumero(c[3]), s.buscarPersona(c[5]));
            t.setPrecio(aNumero(c[4]));
            t.setEnVenta(c[6].compare("true", Qt::CaseInsensitive) == 0);
            t.setImagenPath(c[7]);
            s.terrenos.emplace(t.getId(), t);
        }
        for (const auto& c : leer("transacciones.csv", 9))
            s.historial.push_back({aEntero(c[0]), c[1], c[2], c[3], c[4], c[5], aEntero(c[6]), c[7], aNumero(c[8])});
    }
}

namespace Reporte {
    inline const QStringList MESES{"Agosto", "Septiembre", "Octubre", "Noviembre"};
    struct Mes { double total = 0; int cantidad = 0; };

    inline std::vector<Mes> porMes(const Sistema& s) {
        std::vector<Mes> m(4);
        for (const auto& x : s.historial)
            if (x.mes() >= 8 && x.mes() <= 11) {
                m[x.mes() - 8].total += x.monto;
                m[x.mes() - 8].cantidad++;
            }
        return m;
    }
    inline QString ventas(const Sistema& s) {
        auto m = porMes(s);
        auto fila = [](const QString& a, const QString& b, const QString& c, const QString& d) {
            return a.leftJustified(13) + b.leftJustified(11) + c.leftJustified(23) + d + "\n";
        };
        QString r = "--- REPORTE DE VENTAS: AGOSTO - NOVIEMBRE ---\n"
                  + fila("Mes", "Cantidad", "Total Ventas ($)", "Crecimiento (%)") + QString(65, QChar(0x2500)) + "\n";
        auto pct = [](double antes, double ahora) {
            double v = (ahora - antes) / antes * 100.0;
            return (v >= 0 ? "+" : "") + QString::number(v, 'f', 2) + "%";
        };
        for (int i = 0; i < 4; i++) {
            QString c = i == 0 ? "N/A (base)" : m[i - 1].total == 0 ? "N/A (sin ventas prev.)"
                                                                   : pct(m[i - 1].total, m[i].total);
            r += fila(MESES[i], QString::number(m[i].cantidad), pesos(m[i].total), c);
        }
        r += QString(65, QChar(0x2500)) + "\n";
        r += m[0].total > 0 ? "Crecimiento total Agosto → Noviembre: " + pct(m[0].total, m[3].total)
                            : QString("No hay datos de ventas en Agosto para calcular crecimiento total.");
        return r;
    }
    inline QString graficoASCII(const Sistema& s) {
        auto m = porMes(s);
        double mayor = 0;
        for (const auto& x : m) mayor = std::max(mayor, x.total);
        QString r = "--- GRAFICO DE VENTAS (ASCII) ---\n";
        for (int i = 0; i < 4; i++) {
            int barras = mayor > 0 ? int(m[i].total / mayor * 40) : 0;
            r += MESES[i].leftJustified(11) + "|" + QString(barras, QChar(0x2588)).leftJustified(40)
               + "| " + pesos(m[i].total) + "\n";
        }
        return r;
    }
    inline QString historialCompleto(const Sistema& s) {
        QString r = "--- HISTORIAL DE TRANSACCIONES ---\n";
        if (s.historial.empty()) return r + " No hay transacciones registradas.";
        double total = 0;
        for (const auto& x : s.historial) {
            r += x.toString() + "\n";
            total += x.monto;
        }
        return r + QString(80, QChar(0x2500)) + "\n Total transacciones: " + QString::number(s.historial.size())
                 + " | Monto total: " + pesos(total);
    }
}
