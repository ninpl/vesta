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

#pragma once

#include <chrono>
#include <compare>
#include <string>
#include <string_view>

namespace Base
{
    using Fecha = std::chrono::year_month_day;

    class Duracion
    {
    public:
        using TipoSegundos = std::chrono::seconds;
        using TipoMinutos = std::chrono::duration<float, std::chrono::minutes::period>;
        using TipoHoras = std::chrono::duration<float, std::chrono::hours::period>;
        using TipoDias = std::chrono::duration<float, std::chrono::days::period>;
        using TipoSemanas = std::chrono::duration<float, std::chrono::weeks::period>;
        using TipoMeses = std::chrono::duration<float, std::chrono::months::period>;
        using TipoAnios = std::chrono::duration<float, std::chrono::years::period>;

        explicit Duracion(TipoSegundos segundos);

        Duracion& operator=(TipoSegundos segundos);

        TipoSegundos::rep Segundos() const;
        TipoMinutos::rep Minutos() const;
        TipoHoras::rep Horas() const;
        TipoDias::rep Dias() const;
        TipoSemanas::rep Semanas() const;
        TipoMeses::rep Meses() const;
        TipoAnios::rep Anios() const;

    private:
        TipoSegundos segundos_;
    };

    class FechaParcial final
    {
    public:
        using TipoSinSigno = unsigned short;

        FechaParcial() = default;
        explicit FechaParcial(std::chrono::year anio, std::chrono::month mes, std::chrono::day dia);
        explicit FechaParcial(const Fecha& fecha);
        explicit FechaParcial(std::string_view fecha);

        explicit operator bool() const;
        explicit operator Fecha() const;
        std::chrono::days operator-(const FechaParcial& fecha) const;
        std::strong_ordering operator<=>(const FechaParcial& fecha) const;
        bool operator==(const FechaParcial& fecha) const;

        [[nodiscard]] bool EstaVacia() const;
        [[nodiscard]] std::string ComoTexto() const;

        [[nodiscard]] TipoSinSigno Anio() const;
        [[nodiscard]] TipoSinSigno Mes() const;
        [[nodiscard]] TipoSinSigno Dia() const;

        void EstablecerAnio(TipoSinSigno anio);
        void EstablecerMes(TipoSinSigno mes);
        void EstablecerDia(TipoSinSigno dia);

    private:
        std::chrono::year anio_{};
        std::chrono::month mes_{};
        std::chrono::day dia_{};
    };
}
