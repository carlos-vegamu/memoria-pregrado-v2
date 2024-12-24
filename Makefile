#+ compilar con -fprofile-generate
#+ ejecución corta
#+ compilar con -fprofile-use
OBJS = main.o Node.o Truck.o ProblemInstance.o Reader.o Solution.o Route.o Trip.o Construction.o ReorderNodes.o DosOpt.o  Shift.o OROpt.o ExchangeNodes.o Permutations.o
#CFLAGS = -std=c++1y -O3 -g -ggdb -fprofile-generate #-fmax-errors=1  #-ggdb for debug
CFLAGS = -std=c++1y -O3 -g -ggdb# -fprofile-use #-fmax-errors=1  #-ggdb for debug
#CFLAGS = -std=c++1y -O0 -g -fsanitize=address,undefined

instance=cALL
seed=762
RCL=0.4
TMAX=3600
#TMAX=1000
TMAX2=120
PERT=3
IDSEQ=1

ARGS = $(seed) $(RCL) $(TMAX) $(PERT) $(IDSEQ)
ARGS2 = $(seed) $(RCL) $(TMAX2) $(PERT) $(IDSEQ)

all: MCGB

MCGB: $(OBJS)
	g++ -o MCGB $(OBJS) $(CFLAGS)

%.o: %.cpp
	g++ -c $(CFLAGS) $< -o $@

clean:
	rm -f MCGB *.o
	#rm core

test:
	./MCGB ${instance} ${ARGS}
	#1001 1001002 999 242058 -1 8445 8445 1538281 239926 0 64 17148.4
	#720 720953 699 194927 2 10402 10402 1465314 312893 0 64 14863.1

#COSTO_TPTE = 8610
#INGRESO_LECHE = 25719
#F.O. = 17109


clusters:
	./MCGB c7 $(ARGS2)
	./MCGB c8 $(ARGS2)
	./MCGB c9 $(ARGS2)	
	./MCGB c10 $(ARGS2)
cluster1: 
	./MCGB c1 $(ARGS2)

a55: 
	./MCGB a55-DB $(ARGS2)
	
cluster18: 
	./MCGB c18 $(ARGS2)

cluster14: 
	./MCGB c14 $(ARGS2)

cluster15: 
	./MCGB c15 $(ARGS2)

eil101:
	./MCGB eil101-DB $(ARGS2)

tai75D:
	./MCGB tai75D-DB $(ARGS2)

mn121:
	./MCGB mn121 $(ARGS2)

mn101:
	./MCGB mn101 $(ARGS2)

f135:
	./MCGB f135 $(ARGS2)

tai100:
	./MCGB tai100A $(ARGS2)
	./MCGB tai100B $(ARGS2)
	./MCGB tai100C $(ARGS2)
	./MCGB tai100D $(ARGS2)
