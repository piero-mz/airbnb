// =====================================================
//  Sistema Inteligente de Analisis Airbnb - Avance 1
//  Curso: Estructura de Datos Avanzado
//  Modulos: M1 (Ordenamiento) - M2 (Busqueda Textual) - M3 (Muestreo)
// =====================================================

#include "ConsoleUI.h"
#include "DataLoader.h"
#include "MetricsCollector.h"
#include "QueryManager.h"
#include <filesystem>
#include <iostream>
using namespace std;

int main() {
  std::cout << "===================================================\n";
  std::cout << "  Sistema de Analisis Airbnb - Avance 1\n";
  std::cout << "  Universidad San Ignacio de Loyola\n";
  std::cout << "===================================================\n";

  // Asegurar que existe la carpeta de resultados
  try {
    std::filesystem::create_directory("results");
  } catch (...) {
  }

  // Instanciar componentes (capa de datos + logica + presentacion)
  DataLoader loader;
  MetricsCollector metrics;
  QueryManager manager(loader, metrics);
  ConsoleUI ui(loader, manager, metrics);

  // Iniciar interfaz
  ui.run();

  return 0;
}
