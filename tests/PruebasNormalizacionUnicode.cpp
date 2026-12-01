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
    const QString compatibilidad = QStringLiteral("\uFF21\uFF22\uFF23 \uFB03 \u00E9");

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
            QStringLiteral("ABC ffi \u00E9"),
        "Normalizacion de compatibilidad NFKC"
    );

    correcto &= Comprobar(
        Normalizacion::Normalizar(compatibilidad, Forma::DescomposicionCompatibilidad) ==
            QStringLiteral("ABC ffi e\u0301"),
        "Descomposicion de compatibilidad NFKD"
    );

    correcto &= Comprobar(
        Normalizacion::SonEquivalentes(compuesto, descompuesto),
        "Equivalencia canonica"
    );

    correcto &= Comprobar(
        Normalizacion::PlegarCaso(QStringLiteral("Stra\u00DFe")) == QStringLiteral("stra\u00DFe"),
        "Plegado de caso Unicode simple"
    );

    correcto &= Comprobar(
        Normalizacion::SonEquivalentesSinDistinguirMayusculas(
            QStringLiteral("Stra\u00DFe"),
            QStringLiteral("STRA\u1E9EE")
        ),
        "Equivalencia entre variantes de mayusculas y minusculas"
    );

    correcto &= Comprobar(
        !Normalizacion::SonEquivalentesSinDistinguirMayusculas(
            QStringLiteral("Stra\u00DFe"),
            QStringLiteral("STRASSE")
        ),
        "El plegado simple no expande la eszett a ss"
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
