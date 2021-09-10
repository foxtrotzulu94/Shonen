class Instruction:
    from json import JSONEncoder

    class Serializer(JSONEncoder):
        def default(self, o):
            return o.__dict__

    @staticmethod
    def from_json(data):
        obj = Instruction()
        obj.__dict__ = data
        return obj

    def __init__(self):
        self.opcode = -0x1
        self.mnemonic = "INVALID"
        self.operation = "INVALID"
        self.operands = None
        self.bytes = -1
        self.cycles = -1
        self.flags = None
        self.width = -1
        self.prefix = None
        self.opcode_bin = bin(self.opcode)
        self.opcode_hex = hex(self.opcode)

    def to_comment_string(self):
        return "{} -> {} | size:{} cycles:{} flags: [{}]".format(
            self.opcode_hex,
            self.mnemonic,
            self.bytes,
            self.cycles,
            "" if self.flags is None else ','.join(list(self.flags.values())))

    def __str__(self):
        return "{} ({}) [{} {}] {}".format(self.mnemonic, self.opcode_hex, self.bytes, self.cycles, "" if self.flags is None else self.flags)

    def __repr__(self):
        return self.__str__()

class GeneratorParameters:
    from json import JSONEncoder

    class Serializer(JSONEncoder):
        def default(self, o):
            return o.__dict__

    @staticmethod
    def from_json(data):
        obj.__dict__ = data
        return obj

    def __init__(self):
        pass
#end

tokenize_template = lambda x: x.replace('typename', '').replace('byte', '').replace('Bit','').replace('auto','').replace('bool', '').split(',')

make_template_list = lambda x: [word.rstrip().lstrip() for word in tokenize_template(x)]