#include <iostream>
#include <cassert>
#include <sstream>
#include "exerrdef.hpp"

using namespace ExecErr;

void TestSEECode()
{
    std::cout << "[1/2] Testing SEECode... ";

    // Estado inicial sin error
    SEECode ok;
    assert(!ok);
    assert(ok.code == 0);
    assert(std::string(ok.name) == "not.family");

    // Creación con macro EXECERR_EECODE
    SEECode err = EXECERR_EECODE(true, 404, ErrorFamily::Logic(), "Recurso no encontrado");
    assert(err);
    assert(err.code == 404);
    assert(err.line > 0);
    assert(err.file[0] != '\0');
    assert(err.func[0] != '\0');
    assert(err.message == "Recurso no encontrado");

    // Concatenación de mensajes
    err.ConcatenateMessage("Detalle adicional");
    assert(err.message == "Recurso no encontrado. Detalle adicional");

    // Formato de salida en std::ostream
    std::ostringstream oss;
    oss << err;
    std::string out = oss.str();
    assert(out.find("[logic.error:404] Recurso no encontrado. Detalle adicional") != std::string::npos);

    // Movimiento con EXECERR_MOVE_CODE
    SEECode moved = EXECERR_MOVE_CODE(err);
    assert(moved);
    assert(moved.code == 404);
    assert(moved.message == "Recurso no encontrado. Detalle adicional");

    // Limpieza con Clear()
    moved.Clear();
    assert(!moved);
    assert(moved.code == 0);
    assert(moved.message.empty());

    std::cout << "OK\n";
}

void TestCEEException()
{
    std::cout << "[2/2] Testing CEEException & macros... ";

    bool caught = false;
    try {
        EXECERR_THROW(500, ErrorFamily::StdLib(), "Fallo interno");
    } catch (const CEEException& ex) {
        caught = true;
        assert(ex.code() == 500);
        assert(std::string(ex.category()) == "stdlib.error");
        assert(std::string(ex.what()) == "Fallo interno");
        assert(ex.line() > 0);
        assert(ex.file()[0] != '\0');
    }
    assert(caught);

    // Lanzar desde un SEECode existente con EXECERR_THROW_CODE
    SEECode codeErr = EXECERR_EECODE(true, 101, "custom.family", "Error de red");
    bool caughtFromCode = false;
    try {
        EXECERR_THROW_CODE(codeErr);
    } catch (const CEEException& ex) {
        caughtFromCode = true;
        assert(ex.code() == 101);
        assert(std::string(ex.category()) == "custom.family");
        assert(ex.message() == "Error de red");
    }
    assert(caughtFromCode);

    std::cout << "OK\n";
}

int main()
{
    std::cout << "=== Iniciando suite de pruebas de ExecErr ===\n\n";
    TestSEECode();
    TestCEEException();
    std::cout << "\n=== Todas las pruebas pasaron exitosamente! ===\n";
    return 0;
}
