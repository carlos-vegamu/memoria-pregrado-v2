import os
import re

# Root that contains the Respaldos_S<seed>/ directories.
# Default is the current directory (where new tuning runs write).
# For the archived pre-fix data: RESPALDOS_ROOT=/home/cvega/iraceCarlos/_archive/Respaldos_pre_fix
RESPALDOS_ROOT = os.environ.get("RESPALDOS_ROOT", ".")

def extract_best_results(file_path):
    """
    Extracts the most recent top 3 elite configurations and their mean values from a file.
    """
    with open(file_path, 'r') as file:
        content = file.read()
    
    # Find all elite configuration sections in the file
    elite_sections = re.findall(r'Elite configurations.*?(?=\n\n|\Z)', content, re.DOTALL)
    
    # If no elite sections found, return empty result
    if not elite_sections:
        return "No elite configurations found in this file."
    
    # Use the last (most recent) elite section
    last_section = elite_sections[-1]
    
    # Extract elite configurations from this section
    elite_configs = []
    config_pattern = re.compile(r'\s*(\d+)\s+([\d\.]+)\s+(\d+)\s+(\d+)')
    for line in last_section.split('\n'):
        match = config_pattern.match(line)
        if match:
            elite_configs.append((int(match.group(1)), float(match.group(2)), int(match.group(3)), int(match.group(4))))
            if len(elite_configs) >= 3:  # Take only top 3
                break
    
    # Extract mean values
    mean_values = {}
    for match in re.finditer(r'Best-so-far configuration:\s+(\d+)\s+mean value:\s+([\d\.]+)', content):
        mean_values[int(match.group(1))] = float(match.group(2))
    
    # Format the results
    result = []
    for config in elite_configs:
        id_, rcl, pert, idseq = config
        mean_value = mean_values.get(id_, 'N/A')
        result.append(f"{id_} RCL {rcl:.4f} PERT {pert} IDSEQ {idseq} + mean value {mean_value}")
    
    if not result:
        return "Could not parse elite configurations from this file."
    
    return '\n'.join(result)

def extract_and_append_all_results(folder: str, instance: str, seed: str, output_file):
    """
    Finds ALL matching files, extracts the best results, and appends them to the output file.
    """
    pattern = re.compile(rf'IRACE_{instance}_{seed}\.out(?:_(\d+))?\.log$')
    matching_files = []
    
    # Find all matching files
    for filename in os.listdir(folder):
        if pattern.match(filename):
            matching_files.append(filename)
    
    # Sort files to process them in a logical order
    # This will sort as: .log, _2.log, _3.log, etc.
    matching_files.sort(key=lambda x: int(re.search(r'_(\d+)\.log$', x).group(1)) if re.search(r'_(\d+)\.log$', x) else 0)
    
    if matching_files:
        output_file.write(f"Results from Seed {seed}:\n")
        
        for filename in matching_files:
            file_path = os.path.join(folder, filename)
            
            # Add a label for which specific file this is from
            file_label = re.search(r'_(\d+)\.log$', filename)
            if file_label:
                label = f"File variant {file_label.group(1)}"
            else:
                label = "Main file"
                
            output_file.write(f"From {filename} ({label}):\n")
            results = extract_best_results(file_path)
            output_file.write(results + "\n\n")
    else:
        output_file.write(f"No matching files found for seed {seed}\n\n")

# Example usage with multiple seeds and instances
seeds = [129, 137, 279, 672, 195, 666, 429, 762, 821, 483, 999, 729, 318, 349, 287, 241, 476, 555, 581, 573]
instances = ["c1", "c2", "c3", "c4", "c5", "c6", "c7", "c8", "c9", "c10"]

for instance in instances:
    output_filename = f"input_files/all_best_results_{instance}.txt"
    os.makedirs("input_files", exist_ok=True)
    with open(output_filename, 'w') as output_file:
        output_file.write(f"Best Results for Instance {instance}\n\n")
        for seed in seeds:
            folder = os.path.join(RESPALDOS_ROOT, f"Respaldos_S{seed}")
            if os.path.exists(folder):
                extract_and_append_all_results(folder, instance, str(seed), output_file)
            else:
                output_file.write(f"Folder {folder} not found for seed {seed}\n\n")
    print(f"All results for instance {instance} written to {output_filename}")
