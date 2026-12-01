/*
 * Vesta — adaptación de Taiga
 * Copyright (C) 2010-2026, Eren Okka.
 * Traducción y adaptación al español para Vesta, 2026.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <https://www.gnu.org/licenses/>.
 *
 * Origen: Taiga/src/base/chrono.hpp
 * Commit: 6d94369f6d70ffffaabd3a9a1b862db3a44bd1cf
 */

#include "Tiempo.h"

#include <charconv>
#include <format>

namespace Base
{
    Duracion::Duracion(const TipoSegundos segundos) : segundos_{segundos} {}

    Duracion& Duracion::operator=(const TipoSegundos segundos)
    {
        segundos_ = segundos;
        return *this;
    }

    Duracion::TipoSegundos::rep Duracion::Segundos() const
    {
        return segundos_.count();
    }

    Duracion::TipoMinutos::rep Duracion::Minutos() const
    {
        return std::chrono::duration_cast<TipoMinutos>(segundos_).count();
    }

    Duracion::TipoHoras::rep Duracion::Horas() const
    {
        return std::chrono::duration_cast<TipoHoras>(segundos_).count();
    }

    Duracion::TipoDias::rep Duracion::Dias() const
    {
        return std::chrono::duration_cast<TipoDias>(segundos_).count();
    }

    Duracion::TipoSemanas::rep Duracion::Semanas() const
    {
        return std::chrono::duration_cast<TipoSemanas>(segundos_).count();
    }

    Duracion::TipoMeses::rep Duracion::Meses() const
    {
        return std::chrono::duration_cast<TipoMeses>(segundos_).count();
    }

    Duracion::TipoAnnos::rep Duracion::Annos() const
    {
        return std::chrono::duration_cast<TipoAnnos>(segundos_).count();
    }

    FechaParcial::FechaParcial(const std::chrono::year anno, const std::chrono::month mes,
                               const std::chrono::day dia)
        : anno_{anno}, mes_{mes}, dia_{dia}
    {
    }

    FechaParcial::FechaParcial(const Fecha& fecha)
        : anno_{fecha.year()}, mes_{fecha.month()}, dia_{fecha.day()}
    {
    }

    FechaParcial::FechaParcial(const std::string_view fecha)
    {
        static constexpr auto ConvertirSinSigno = [](const std::string_view texto)
        {
            TipoSinSigno valor{0};
            std::from_chars(texto.data(), texto.data() + texto.size(), valor, 10);
            return valor;
        };

        // Convierte el formato AAAA-MM-DD.
        if (fecha.size() >= 10)
        {
            EstablecerAnno(ConvertirSinSigno(fecha.substr(0, 4)));
            EstablecerMes(ConvertirSinSigno(fecha.substr(5, 2)));
            EstablecerDia(ConvertirSinSigno(fecha.substr(8, 2)));
        }
    }

    FechaParcial::operator bool() const
    {
        return Anno() && Mes() && Dia();
    }

    FechaParcial::operator Fecha() const
    {
        return Fecha{anno_, mes_, dia_};
    }

    std::chrono::days FechaParcial::operator-(const FechaParcial& fecha) const
    {
        return std::chrono::sys_days{static_cast<Fecha>(*this)} -
               std::chrono::sys_days{static_cast<Fecha>(fecha)};
    }

    std::strong_ordering FechaParcial::operator<=>(const FechaParcial& fecha) const
    {
        static constexpr auto CompararParcial = [](const auto& izquierda, const auto& derecha)
        {
            if (!izquierda) return std::strong_ordering::greater;
            if (!derecha) return std::strong_ordering::less;
            return izquierda <=> derecha;
        };

        if (Anno() != fecha.Anno())
            return CompararParcial(Anno(), fecha.Anno());

        if (Mes() != fecha.Mes())
            return CompararParcial(Mes(), fecha.Mes());

        if (Dia() != fecha.Dia())
            return CompararParcial(Dia(), fecha.Dia());

        return std::strong_ordering::equal;
    }

    bool FechaParcial::operator==(const FechaParcial& fecha) const
    {
        return std::is_eq(*this <=> fecha);
    }

    bool FechaParcial::EstaVacia() const
    {
        return !Anno() && !Mes() && !Dia();
    }

    std::string FechaParcial::ComoTexto() const
    {
        return std::format("{:0>4}-{:0>2}-{:0>2}", Anno(), Mes(), Dia()); // AAAA-MM-DD
    }

    FechaParcial::TipoSinSigno FechaParcial::Anno() const
    {
        return static_cast<TipoSinSigno>(static_cast<int>(anno_));
    }

    FechaParcial::TipoSinSigno FechaParcial::Mes() const
    {
        return static_cast<TipoSinSigno>(static_cast<unsigned int>(mes_));
    }

    FechaParcial::TipoSinSigno FechaParcial::Dia() const
    {
        return static_cast<TipoSinSigno>(static_cast<unsigned int>(dia_));
    }

    void FechaParcial::EstablecerAnno(const TipoSinSigno anno)
    {
        anno_ = std::chrono::year{anno};
    }

    void FechaParcial::EstablecerMes(const TipoSinSigno mes)
    {
        mes_ = std::chrono::month{mes};
    }

    void FechaParcial::EstablecerDia(const TipoSinSigno dia)
    {
        dia_ = std::chrono::day{dia};
    }
}
