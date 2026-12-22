import os
import shlex

import lit.formats

config.name = 'Pallas RV'
config.test_format = lit.formats.ShTest(False)
config.suffixes = ['.ll', '.c', '.cpp']
config.test_source_root = os.path.dirname(__file__)

project = os.path.dirname(config.test_source_root)
spectral_bin = os.path.join(project, '..', 'spectral', '.build', 'bin')
config.environment['PATH'] = os.pathsep.join(
    [config.llvm_tools, config.environment['PATH'], spectral_bin]
)
config.environment['PALLAS_RV_PLUGIN'] = config.plugin
config.environment['PALLAS_RV_RUNTIME'] = config.runtime
config.environment['PALLAS_RV_OPT'] = config.opt

config.substitutions.extend(
    [
        ('%pallas-rv', shlex.quote(os.path.join(project, 'tools', 'pallas-rv.sh'))),
        ('%opt', shlex.quote(config.opt)),
        ('%plugin', shlex.quote(config.plugin)),
    ]
)
