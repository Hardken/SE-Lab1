#!/bin/bash
# Genera y empaqueta todos los archivos de test_data en battlefs automáticamente
if [ ! -x ./battlefs ]; then
  echo "Compila primero con 'make'"
  exit 1
fi

if [ ! -d test_data ]; then
  echo "Directorio test_data no existe. Ejecuta generate_test_files.py primero."
  exit 1
fi

# Iniciar FS y agregar todos los archivos
# Construimos un input here-doc con todos los create y un save final
{
  echo "init"
  for f in test_data/*.txt; do
    echo "create $f"
  done
  echo "save battlefs_data.bin"
  echo "exit"
} | ./battlefs

echo "Empaquetado completado: battlefs_data.bin"