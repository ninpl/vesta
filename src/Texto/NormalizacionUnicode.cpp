#include "NormalizacionUnicode.h"

namespace Texto
{
    QString NormalizacionUnicode::Normalizar(const QString& texto, const Forma forma)
    {
        switch (forma)
        {
            case Forma::DescomposicionCanonica:
                return texto.normalized(QString::NormalizationForm_D);

            case Forma::ComposicionCanonica:
                return texto.normalized(QString::NormalizationForm_C);

            case Forma::DescomposicionCompatibilidad:
                return texto.normalized(QString::NormalizationForm_KD);

            case Forma::ComposicionCompatibilidad:
                return texto.normalized(QString::NormalizationForm_KC);
        }

        return texto.normalized(QString::NormalizationForm_C);
    }

    QString NormalizacionUnicode::PlegarCaso(const QString& texto)
    {
        const QString plegado = texto.normalized(QString::NormalizationForm_C).toCaseFolded();
        return plegado.normalized(QString::NormalizationForm_C);
    }

    bool NormalizacionUnicode::SonEquivalentes(const QString& primero, const QString& segundo)
    {
        return Normalizar(primero) == Normalizar(segundo);
    }

    bool NormalizacionUnicode::SonEquivalentesSinDistinguirMayusculas(
        const QString& primero,
        const QString& segundo
    )
    {
        return PlegarCaso(primero) == PlegarCaso(segundo);
    }
}
