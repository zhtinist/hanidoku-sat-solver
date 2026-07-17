from sympy.logic.boolalg import to_cnf
from sympy.abc import A,B,C,D,E,F,G,H
#print(to_cnf((A&B&C)|(B&C&D)|(C&D&E)|(D&E&F)))
print(to_cnf((A&B&C&D)|(B&C&D&E)|(C&D&E&F)|(D&E&F&G)|(E&F&G&H)))