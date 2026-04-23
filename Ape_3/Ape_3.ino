// --- DEFINICIÓN DE PINES ---
const int pinCanal1 = 2; // Señal del 555
const int pinCanal2 = 3; // Señal del Flip-Flop

// --- ESTRUCTURA MULTICANAL ---
// Creamos una estructura para manejar las variables de cada señal
struct AnalizadorSenal {
  int pin;
  int estadoAnterior;
  unsigned long tiempoAnteriorFlanco;
  unsigned long tiempoCambio;
  unsigned long tHigh;
  unsigned long tLow;
  float periodo;
  float frecuencia;
  float duty;

  // Constructor para inicializar el canal
  AnalizadorSenal(int p) {
    pin = p;
    estadoAnterior = LOW;
    tiempoAnteriorFlanco = 0;
    tiempoCambio = 0;
    tHigh = 0;
    tLow = 0;
    periodo = 0;
    frecuencia = 0;
    duty = 0;
  }
};

// --- PROTOTIPOS ---
void procesarSenal(AnalizadorSenal &canal, unsigned long tiempoActual);
void imprimirDatos(String nombre, AnalizadorSenal canal);

// Instanciamos nuestros dos canales
AnalizadorSenal senal555(pinCanal1);
AnalizadorSenal senalFF(pinCanal2);

// Temporizadores para controlar cuándo graficar y cuándo imprimir texto
unsigned long ultimoPrint = 0;
unsigned long ultimoPlot = 0;

void setup() {
  Serial.begin(9600);
  pinMode(senal555.pin, INPUT);
  pinMode(senalFF.pin, INPUT);
  Serial.println("Iniciando analizador de señales...");
}

void loop() {
  // Capturamos el tiempo actual una sola vez por ciclo
  unsigned long tiempoActual = millis(); 

  // 1. Procesamos ambas señales a máxima velocidad para la matemática
  procesarSenal(senal555, tiempoActual);
  procesarSenal(senalFF, tiempoActual);

  // 2. Lógica del Plotter (Código 2) - Se ejecuta cada 20ms
  if (tiempoActual - ultimoPlot >= 20) {
    int val555 = digitalRead(pinCanal1) * 5; 
    int valFF = (digitalRead(pinCanal2) * 5) + 6; // +6 de offset para graficar arriba

    // Enviamos SOLO los números separados por una coma para el gráfico
    Serial.print(val555);
    Serial.print(",");
    Serial.println(valFF);
    
    ultimoPlot = tiempoActual;
  }

  // 3. Lógica del texto (Código 1) - Se ejecuta cada 1000ms (1 segundo)
  if (tiempoActual - ultimoPrint >= 1000) {
    imprimirDatos("Canal 1 (555)", senal555);
    imprimirDatos("Canal 2 (Flip-Flop)", senalFF);
    Serial.println("------------------------------------------------");
    
    ultimoPrint = tiempoActual;
  }
}

// --- ALGORTIMO 1: DETECCIÓN DE FLANCO ASCENDENTE ---
void procesarSenal(AnalizadorSenal &canal, unsigned long tiempoActual) {
  
  // 1.1: Leer estado actual
  int estadoActual = digitalRead(canal.pin);

  // --- ALGORTIMO 4: MEDICIÓN DE DUTY CYCLE ---
  if (estadoActual != canal.estadoAnterior) {
    if (estadoActual == HIGH) {
      canal.tLow = tiempoActual - canal.tiempoCambio;
    } else {
      canal.tHigh = tiempoActual - canal.tiempoCambio;
    }
    canal.tiempoCambio = tiempoActual;

    // Cálculo matemático del Duty Cycle
    if ((canal.tHigh + canal.tLow) > 0) {
  canal.duty = ((float)canal.tHigh / (canal.tHigh + canal.tLow)) * 100.0;
}
  }

  // --- ALGORTIMO 1 Y 2: DETECCIÓN DE FLANCO ASCENDENTE Y MEDICIÓN DE PERIODO ---
  if (estadoActual == HIGH && canal.estadoAnterior == LOW) {
    
    // Validamos que no sea la primera lectura
    if (canal.tiempoAnteriorFlanco > 0) { 
      canal.periodo = tiempoActual - canal.tiempoAnteriorFlanco;
      
      // --- ALGORTIMO 3: CÁLCULO DE FRECUENCIA ---
      if (canal.periodo > 0) {
        canal.frecuencia = 1000.0 / canal.periodo; // 1000 ms = 1 Hz
      }
    }
    canal.tiempoAnteriorFlanco = tiempoActual; 
  }

  // Guardar estado actual como anterior
  canal.estadoAnterior = estadoActual;
}

// --- FUNCIÓN AUXILIAR PARA MOSTRAR DATOS ---
void imprimirDatos(String nombre, AnalizadorSenal canal) {
  Serial.print(nombre);
  Serial.print(" | Frecuencia: "); Serial.print(canal.frecuencia, 2); Serial.print(" Hz");
  Serial.print(" | Periodo: "); Serial.print(canal.periodo, 0); Serial.print(" ms");
  Serial.print(" | Duty: "); Serial.print(canal.duty, 1); Serial.println(" %");
}