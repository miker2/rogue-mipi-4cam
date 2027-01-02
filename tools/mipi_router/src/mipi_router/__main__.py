"""python -m mipi_router plan in.json out.json  |  slow in.json plan.json BINARY [rounds seconds greed threads previous.out]  |  extract/apply/dsn/ses board.kicad_pcb file"""

import sys

cmd, a, b = sys.argv[1:4]
if cmd == "plan":
    from .plan import main

    main(a, b)
elif cmd == "slow":
    from .slow import main

    main(a, b, sys.argv[4], *map(int, sys.argv[5:7]), *map(float, sys.argv[7:9]), *sys.argv[9:10])
else:
    from . import board

    {"extract": board.extract, "apply": board.apply, "dsn": board.export_dsn, "ses": board.import_ses}[cmd](a, b)
