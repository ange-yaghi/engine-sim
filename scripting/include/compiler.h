#ifndef ATG_ENGINE_SIM_COMPILER_H
#define ATG_ENGINE_SIM_COMPILER_H

#include "language_rules.h"

#include "engine_sim.h"
#include "piranha.h"

#include <string>
#include <vector>

namespace es_script {

    class Compiler {
    public:
        struct Output {
            Engine *engine = nullptr;
            Vehicle *vehicle = nullptr;
            Transmission *transmission = nullptr;
            Simulator::Parameters simulatorParameters;
            ApplicationSettings applicationSettings;
            bool applicationSettingsSpecified = false;

            std::vector<Function *> functions;
        };

    private:
        static Output *s_output;

    public:
        Compiler();
        ~Compiler();

        static Output *output();

        // Loads an engine from a script file. The script can either
        //   1. set the engine with its top-level statements (like main.mr),
        //   2. define a main node that sets the engine, or
        //   3. only define a node that outputs an engine.
        // Returns false and describes the problem in error if the script doesn't
        // yield an engine.
        static bool loadFile(const std::string &path, Output *target, std::string *error);

        void initialize();
        bool compile(const piranha::IrPath &path);
        Output execute();
        void destroy();

        const std::string &getError() const { return m_error; }

    private:
        static bool run(
            const std::string &path,
            Output *target,
            std::string *error,
            std::string *entryPoint);

        std::string findEntryPoint() const;
        void printError(const piranha::CompilationError *err, std::ofstream &file) const;

    private:
        LanguageRules m_rules;
        piranha::Compiler *m_compiler;
        piranha::NodeProgram m_program;
        piranha::IrCompilationUnit *m_unit;
        std::string m_error;
    };

} /* namespace es_script */

#endif /* ATG_ENGINE_SIM_COMPILER_H */