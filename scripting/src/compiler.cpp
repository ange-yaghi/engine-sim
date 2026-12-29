#include "../include/compiler.h"

#include <filesystem>
#include <fstream>
#include <random>

namespace {
    // Determines whether a node can be passed to set_engine
    bool isEngineDefinition(piranha::IrNodeDefinition *definition) {
        while (definition != nullptr) {
            if (definition->isBuiltin()) {
                return definition->getBuiltinName() == "__engine_sim__engine";
            }

            const piranha::IrAttributeDefinitionList *attributes =
                definition->getAttributeDefinitionList();
            piranha::IrAttributeDefinition *alias = (attributes != nullptr)
                ? attributes->getAliasOutput()
                : nullptr;
            if (alias == nullptr) return false;

            // The type of the output is either declared or that of its value
            if (alias->getImmediateTypeDefinition() != nullptr) {
                definition = alias->getImmediateTypeDefinition();
                continue;
            }

            piranha::IrValue *value = alias->getDefaultValue();
            if (value == nullptr) return false;

            piranha::IrNode *node = nullptr;
            if (value->getType() == piranha::IrValue::ValueType::NodeReference) {
                node = static_cast<piranha::IrValueNodeRef *>(value)->getValue();
            }
            else if (value->getType() == piranha::IrValue::ValueType::ConstantLabel) {
                piranha::IrParserStructure *reference = definition->resolveLocalName(
                    static_cast<piranha::IrValueLabel *>(value)->getValue());
                node = (reference != nullptr) ? reference->getAsNode() : nullptr;
            }

            definition = (node != nullptr) ? node->getDefinition() : nullptr;
        }

        return false;
    }
} /* namespace */

es_script::Compiler::Output *es_script::Compiler::s_output = nullptr;

es_script::Compiler::Compiler() {
    m_compiler = nullptr;
    m_unit = nullptr;
}

es_script::Compiler::~Compiler() {
    assert(m_compiler == nullptr);
}

es_script::Compiler::Output *es_script::Compiler::output() {
    if (s_output == nullptr) {
        s_output = new Output;
    }

    return s_output;
}

void es_script::Compiler::initialize() {
    m_compiler = new piranha::Compiler(&m_rules);
    m_compiler->setFileExtension(".mr");

    m_compiler->addSearchPath("../../es/");
    m_compiler->addSearchPath("../es/");
    m_compiler->addSearchPath("es/");

    // Lets scripts outside of the assets directory import themes and engines
    m_compiler->addSearchPath("../assets/");

    m_rules.initialize();
}

bool es_script::Compiler::compile(const piranha::IrPath &path) {
    bool successful = false;

    std::ofstream file("error_log.log", std::ios::out);
    piranha::IrCompilationUnit *unit = m_compiler->compile(path);
    if (unit == nullptr) {
        m_error = "Can't find file: " + path.toString();
        file << m_error << "\n";
    }
    else {
        const piranha::ErrorList *errors = m_compiler->getErrorList();
        if (errors->getErrorCount() == 0) {
            m_unit = unit;
            unit->build(&m_program);

            m_program.initialize();

            successful = true;
        }
        else {
            const piranha::CompilationError *first = errors->getCompilationError(0);
            m_error =
                first->getCompilationUnit()->getPath().getStem()
                + "(" + std::to_string(first->getErrorLocation()->lineStart) + "): "
                + first->getErrorCode().info;

            for (int i = 0; i < errors->getErrorCount(); ++i) {
                printError(errors->getCompilationError(i), file);
            }
        }
    }

    file.close();

    return successful;
}

es_script::Compiler::Output es_script::Compiler::execute() {
    // Objects created by the previous script are not owned by the compiler
    *output() = Output();

    const bool result = m_program.execute();

    if (!result) {
        m_error = "Runtime error: " + m_program.getRuntimeError();
    }

    return *output();
}

void es_script::Compiler::destroy() {
    m_program.free();
    m_compiler->free();

    delete m_compiler;
    m_compiler = nullptr;
    m_unit = nullptr;
}

bool es_script::Compiler::loadFile(
    const std::string &path,
    Output *target,
    std::string *error)
{
    std::string entryPoint;
    if (run(path, target, error, &entryPoint)) return true;
    if (entryPoint.empty()) return false;

    // The script only contains definitions, so a second script is needed to
    // instantiate them.
    namespace fs = std::filesystem;

    std::error_code fsError;
    const fs::path scriptPath = fs::absolute(path, fsError);
    const fs::path launcherPath =
        fs::temp_directory_path(fsError)
        / ("engine_sim_launcher_" + std::to_string(std::random_device()()) + ".mr");

    std::ofstream launcher(launcherPath);
    launcher
        << "import \"engine_sim.mr\"\n"
        << "import \"" << scriptPath.generic_string() << "\"\n"
        << entryPoint << "\n";
    launcher.close();

    if (!launcher) {
        *error = "Can't write to " + launcherPath.string();
        fs::remove(launcherPath, fsError);
        return false;
    }

    const bool loaded = run(launcherPath.string(), target, error, nullptr);
    fs::remove(launcherPath, fsError);

    return loaded;
}

bool es_script::Compiler::run(
    const std::string &path,
    Output *target,
    std::string *error,
    std::string *entryPoint)
{
    Compiler compiler;
    compiler.initialize();

    *target = Output();
    if (compiler.compile(path)) {
        *target = compiler.execute();

        if (target->engine == nullptr) {
            if (compiler.m_error.empty()) {
                compiler.m_error = "No engine is defined in this file";
                if (entryPoint != nullptr) *entryPoint = compiler.findEntryPoint();
            }

            delete target->vehicle;
            delete target->transmission;
            *target = Output();
        }
    }

    *error = compiler.m_error;
    compiler.destroy();

    return target->engine != nullptr;
}

std::string es_script::Compiler::findEntryPoint() const {
    std::string engineName;
    for (int i = 0; i < m_unit->getNodeDefinitionCount(); ++i) {
        piranha::IrNodeDefinition *definition = m_unit->getNodeDefinition(i);
        if (definition->getName() == "main") return "main()";

        // Definitions usually build on the ones above them
        if (isEngineDefinition(definition)) engineName = definition->getName();
    }

    return engineName.empty() ? "" : "set_engine(" + engineName + "())";
}

void es_script::Compiler::printError(
    const piranha::CompilationError *err,
    std::ofstream &file) const
{
    const piranha::ErrorCode_struct &errorCode = err->getErrorCode();
    file << err->getCompilationUnit()->getPath().getStem()
        << "(" << err->getErrorLocation()->lineStart << "): error "
        << errorCode.stage << errorCode.code << ": " << errorCode.info << std::endl;

    piranha::IrContextTree *context = err->getInstantiation();
    while (context != nullptr) {
        piranha::IrNode *instance = context->getContext();
        if (instance != nullptr) {
            const std::string instanceName = instance->getName();
            const std::string definitionName = (instance->getDefinition() != nullptr)
                ? instance->getDefinition()->getName()
                : "<Type Error>";
            const std::string formattedName = (instanceName.empty())
                ? "<unnamed> " + definitionName
                : instanceName + " " + definitionName;

            file
                << "       While instantiating: "
                << instance->getParentUnit()->getPath().getStem()
                << "(" << instance->getSummaryToken()->lineStart << "): "
                << formattedName << std::endl;
        }

        context = context->getParent();
    }
}
