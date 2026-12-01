#include <cstdio>

#include <QString>

#include "Texto/NormalizacionUnicode.h"

namespace
{
    bool Comprobar(const bool condicion, const char* nombre)
    {
        std::fprintf(condicion ? stdout : stderr, "[%s] %s\n", condicion ? "OK" : "ERROR", nombre);
        return condicion;
    }
}

int main()
{
    using Forma = Texto::NormalizacionUnicode::Forma;
    using Normalizacion = Texto::NormalizacionUnicode;

    const QString compuesto = QStringLiteral("\u00E9");
    const QString descompuesto = QStringLiteral("e\u0301");
    const QString compatibilidad = QStringLiteral("\uFF21\uFF22\uFF23 \uFB03");

    bool correcto = true;

    correcto &= Comprobar(
        Normalizacion::Normalizar(descompuesto) == compuesto,
        "Composicion canonica NFC"
    );

    correcto &= Comprobar(
        Normalizacion::Normalizar(compuesto, Forma::DescomposicionCanonica) == descompuesto,
        "Descomposicion canonica NFD"
    );

    correcto &= Comprobar(
        Normalizacion::Normalizar(compatibilidad, Forma::ComposicionCompatibilidad) ==
            QStringLiteral("ABC ffi"),
        "Normalizacion de compatibilidad NFKC"
    );

    correcto &= Comprobar(
        Normalizacion::SonEquivalentes(compuesto, descompuesto),
        "Equivalencia canonica"
    );

    correcto &= Comprobar(
        Normalizacion::PlegarCaso(QStringLiteral("Stra\u00DFe")) == QStringLiteral("strasse"),
        "Plegado Unicode completo de mayusculas"
    );

    correcto &= Comprobar(
        Normalizacion::SonEquivalentesSinDistinguirMayusculas(
            QStringLiteral("Stra\u00DFe"),
            QStringLiteral("STRASSE")
        ),
        "Comparacion sin distinguir mayusculas"
    );

    correcto &= Comprobar(
        !Normalizacion::SonEquivalentesSinDistinguirMayusculas(
            QStringLiteral("caf\u00E9"),
            QStringLiteral("cafe")
        ),
        "La comparacion conserva las diferencias de acentos"
    );

    correcto &= Comprobar(
        Normalizacion::Normalizar(QString()) == QString(),
        "Cadena vacia"
    );

    return correcto ? 0 : 1;
}
