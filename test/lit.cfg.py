import os
import shlex

import lit.formats

config.name = 'Pallas RV'
config.test_format = lit.formats.ShTest(False)
config.suffixes = ['.ll']
config.test_source_root = os.path.dirname(__file__)

config.substitutions.extend(
    [
        ('%opt', shlex.quote(config.opt)),
        ('%plugin', shlex.quote(config.plugin)),
    ]
)
