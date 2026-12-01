#include <QCoreApplication>
#include <QDebug>
#include <QString>

#include "Texto/NormalizacionUnicode.h"

namespace
{
    bool Comprobar(const bool condicion, const QString& nombre)
    {
        if (!condicion)
        {
            qCritical().noquote() << QStringLiteral("[ERROR] %1").arg(nombre);
            return false;
        }

        qInfo().noquote() << QStringLiteral("[OK] %1").arg(nombre);
        return true;
    }
}

int main(int argc, char* argv[])
{
    QCoreApplication aplicacion(argc, argv);
    using Forma = Texto::NormalizacionUnicode::Forma;
    using Normalizacion = Texto::NormalizacionUnicode;

    const QString compuesto = QStringLiteral("\u00E9");
    const QString descompuesto = QStringLiteral("e\u0301");
    const QString compatibilidad = QStringLiteral("\uFF21\uFF22\uFF23 \uFB03");

    bool correcto = true;

    correcto &= Comprobar(
        Normalizacion::Normalizar(descompuesto) == compuesto,
        QStringLiteral("Composicion canonica NFC")
    );

    correcto &= Comprobar(
        Normalizacion::Normalizar(compuesto, Forma::DescomposicionCanonica) == descompuesto,
        QStringLiteral("Descomposicion canonica NFD")
    );

    correcto &= Comprobar(
        Normalizacion::Normalizar(compatibilidad, Forma::ComposicionCompatibilidad) ==
            QStringLiteral("ABC ffi"),
        QStringLiteral("Normalizacion de compatibilidad NFKC")
    );

    correcto &= Comprobar(
        Normalizacion::SonEquivalentes(compuesto, descompuesto),
        QStringLiteral("Equivalencia canonica")
    );

    correcto &= Comprobar(
        Normalizacion::PlegarCaso(QStringLiteral("Stra\u00DFe")) == QStringLiteral("strasse"),
        QStringLiteral("Plegado Unicode completo de mayusculas")
    );

    correcto &= Comprobar(
        Normalizacion::SonEquivalentesSinDistinguirMayusculas(
            QStringLiteral("Stra\u00DFe"),
            QStringLiteral("STRASSE")
        ),
        QStringLiteral("Comparacion sin distinguir mayusculas")
    );

    correcto &= Comprobar(
        !Normalizacion::SonEquivalentesSinDistinguirMayusculas(
            QStringLiteral("caf\u00E9"),
            QStringLiteral("cafe")
        ),
        QStringLiteral("La comparacion conserva las diferencias de acentos")
    );

    correcto &= Comprobar(
        Normalizacion::Normalizar(QString()) == QString(),
        QStringLiteral("Cadena vacia")
    );

    return correcto ? 0 : 1;
}
