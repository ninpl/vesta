<div align="center">

```ocaml
NUNCA OMITIR / IGNORAR / EVITAR LEERME
```

</div>

<h1 align="center">
  <br>
  <a href="https://github.com/Nervelink/nvh"><img src="./res/logo.png" alt="LogoRepo" width="100"></a>
  <br>
  NERvHUB
  <br>
</h1>

<h4 align="center">Plataforma de gestión y distribución de productos, paquetes y repositorios del ecosistema <a href="https://github.com/Nervelink/alexandria" target="_blank">Nerve Link</a> para Unity.</h4>

<p align="center">
  <a href="https://trello.com/c/0VubAvQH/49-nvh">
    <img src="https://img.shields.io/badge/Trello-Activo-blue?style=flat&logo=trello"
         alt="Trello">
  </a>
  <a href="https://unity.com/">
    <img src="https://img.shields.io/badge/Unity-7.0%2B-blue?style=flat&logo=unity"
         alt="Unity">
  </a>
  <a href="https://github.com/Nervelink/nvh">
    <img src="https://img.shields.io/badge/Privado-%C2%A9-blue">
  </a>
</p>

<pre align="center">
  <a href="#configuracion">CONFIGURACION</a> • <a href="#dependencias">DEPENDENCIAS</a> • <a href="#descargar">DESCARGAR</a> • <a href="#colaboradores">COLABORADORES</a> • <a href="#licencia">LICENCIA</a>
</pre>
<h1>
  <a href="#--------">
    <img alt="" align="right" src="https://badges.pufler.dev/visits/owl4ce/dotfiles?style=flat-square&label=&color=000000&logo=github&logoColor=white&labelColor=000000"/>
  </a>
</h1>

<p align="center">
  <sup>
      <img src="./res/idioma.png" width="18" height="18">
      <sup>
            Español,
            <strike>Ingles</strike>,
            <strike>Chino (中文)</strike>
      </sup>
  </sup>
</p>

<p align="center"><img src="./res/fondo.png" width=600 alt="Imagen del ejemplo"></p>

<p align="center"><em>Panel de control inicial de NERvHUB.</em></p>

## :octocat: ‎ <sup><sub><samp>¡HOLA! ¡GRACIAS POR VENIR!</samp></sub></sup>

<img src="./res/info.png" align="right"
     alt="Info" width="400" height="640">
     
**Nerve Hub (Nvh)** es la plataforma de gestión de productos del ecosistema Nerve Link.

Su función es centralizar el catálogo, la distribución, la instalación y el mantenimiento de los productos utilizados en los proyectos desarrollados con Unity.

Cada producto dispone de una definición que establece su identidad, versión, dependencias, método de instalación y procedencia. Los contenidos se distribuyen principalmente mediante repositorios Git, aunque también se admite la importación de archivos UnityPackage.

Nerve Hub permite:

- Consultar los productos disponibles en el catálogo.
- Instalar y desinstalar productos.
- Preparar y aplicar actualizaciones.
- Activar y desactivar productos instalados.
- Gestionar dependencias entre productos.
- Mantener copias locales de los repositorios.
- Publicar cambios desde los proyectos de desarrollo.

Nerve Hub funciona desde el editor de Unity mediante una ventana de administración propia, accesible desde el menú **Nerve Link → Nervhub**.

## 🌐 Ecosistema Nerve Link

Nerve Link está organizado en diferentes productos que cumplen responsabilidades independientes dentro del ecosistema.

### Nerve Hub (Nvh)

Gestor principal de productos y repositorios. Mantiene el catálogo centralizado y proporciona las operaciones necesarias para incorporar productos a los proyectos Unity.

### Nerve SDK (Nvs)

Biblioteca de funcionalidades compartidas de Nerve Link. Proporciona componentes y sistemas reutilizables para los diferentes productos del ecosistema.

### Pandora

Plataforma independiente que dispone de su propio sistema de gestión de módulos, integraciones y componentes experimentales.

Nerve Hub puede distribuir Pandora como un producto, pero no administra directamente sus paquetes internos. Esta responsabilidad corresponde al propio gestor de Pandora.

Cada plataforma mantiene su almacenamiento y organización de repositorios de manera independiente.

```text
Nerve Link
│
├── Nvh · Nerve Hub
│   ├── Catálogo de productos
│   ├── Instalaciones
│   └── Repositorios
│
├── Nvs · Nerve SDK
│   └── Biblioteca compartida
│
└── Pandora
    ├── Gestor de paquetes
    ├── Módulos
    ├── Integraciones
    └── Experimentales
```

## 📦 Gestión de repositorios

Nerve Hub administra las copias locales de los repositorios Git utilizados para distribuir y desarrollar productos.

Cada fuente se configura mediante una `FuenteRepositorio`, que define el nombre, la URL, la rama y el directorio del producto dentro del repositorio.

### Tipos de repositorio

Existen dos modalidades de almacenamiento:

**Caché**

Almacena copias temporales de los repositorios utilizadas durante las operaciones de instalación y actualización.

Estas copias pueden eliminarse y descargarse nuevamente cuando sea necesario.

**Desarrollo**

Mantiene copias persistentes de los repositorios destinadas al trabajo y publicación de productos.

Conserva las modificaciones locales y permite sincronizar el contenido del proyecto con su repositorio de origen.

### Sparse Checkout

Nerve Hub utiliza Git Sparse Checkout para limitar el contenido materializado en las copias locales a las rutas necesarias para cada producto.

Esto permite trabajar con repositorios que contienen varios productos independientes sin necesidad de mantener todo su contenido visible en cada copia de trabajo.



<div align="center">

```ocaml
CLIC O TOQUE ❲☰❳ PARA VER EL ESPEJO
```

</div>
<p align="right">
  [<a href="https://gitlab.com/Nervelink/Herramientas/NERvHUD">espejo</a>]
</p>

## ⚙️ <samp>Configuracion</samp>

Requisitos

* Unity 7.0+
* Git instalado y accesible desde el sistema.
* Conexión a Internet para acceder a los repositorios remotos.

Clonar el repositorio:
```powershell
git clone https://github.com/Nervelink/nvh.git
```

1- Abrir el directorio src como proyecto de Unity.
2- Una vez cargado el proyecto, acceder al administrador desde:
```powershell
Nerve Link → Nervhub
```

## 🧩 <samp>Dependencias</samp>

| Nombre                                                                                                 | Version                                                              | Licencia |
|:-----------------------------------------------------------------------------------------------------------|:---------------------------------------------------------------------|:------------------------------|
| [Terminal-Icons](https://github.com/devblackops/Terminal-Icons)                       | 0.10.0 | [MIT](https://github.com/devblackops/Terminal-Icons/blob/main/LICENSE)    |
| [posh-git](https://github.com/dahlbyk/posh-git)            | 1.1.0 | [MIT](https://github.com/dahlbyk/posh-git/blob/master/LICENSE.txt)   |
| [FiraCode](https://github.com/tonsky/FiraCode)                       | 6.2 | [OFL-1.1](https://github.com/tonsky/FiraCode/blob/master/LICENSE)    |
 

## ⬇️ <samp>Descargar</samp>

Puede [descargar](https://github.com/Nervelink/nvh/releases) la última versión instalable de **NERvHUB**.

## 👥 Colaboradores

1. ¡Bifurcalo!
2. Crea tu rama de características: `git checkout -b my-new-feature`
3. Confirme sus cambios: `git commit -am 'Add some feature'`
4. Empuje la rama: `git push origin my-new-feature`
5. Envíe una pull request: D

El proyecto ahora es mantenido por [N9+](https://github.com/ninpl) con ayuda de los colaboradores ([lista](https://github.com/Nervelink/nvh/graphs/contributors)).

<!-- ALL-CONTRIBUTORS-LIST:START - Do not remove or modify this section -->
<!-- prettier-ignore -->

| [<img src="https://avatars3.githubusercontent.com/u/7427480?s=460&u=6c19110c744836fd6265dd1b4781e6ddd22dd20a&v=4" width="100px;"/><br /><sub><b>N9+</b></sub>](https://ninpl.com/)<br />  |
 | :-----------------------------------------------------------------------------------------------------------------------------------------------------------: |

<!-- ALL-CONTRIBUTORS-LIST:END -->

## 🙏 <samp>Agradecimientos</samp>

|           |   | Inspiración y Recursos     |         |    Licencia        |
|:---------:|:-:|:-------------------------------|:--------------------|:----------:|
|  Readme | 1 | [Harry Kurn](https://github.com/owl4ce)  |   |   [GPL-3.0](https://github.com/owl4ce/dotfiles/blob/ng/LICENSE)         |
|  contributors-img  | 2 | [Suguru Inatomi](https://github.com/lacolaco)         |   | Sin Licencia |
|  Shields  | 3 | [Thaddée Tyl](https://github.com/espadrine)         |   | [CC0 LICENSE](https://github.com/badges/shields/blob/master/LICENSE) |

## 🛡️ <samp>Politica de seguridad</samp>

[Leer](./SECURITY.md).

## 📜 <samp>Licencia</samp>

<pre align="center">
  <a href="https://github.com/Nervelink/nvh">PRIVADO</a> • <a href="https://nerve-link.com/">nerve-link.com</a> • <a href="https://github.com/Nervelink">@nervelink</a> • <a href="https://x.com/nervelink">@nervelink</a> • <a href="https://discord.gg/RT9kwXgZYa">Discord</a>
</pre>

<pre align="center">
  <a href="#readme">VOLVER ARRIBA</a>
</pre>
