import sys
import csv
import matplotlib.pyplot as plt
import numpy as np 
import argparse

def calculate_entropy(data):
    if not data:
        return 0.0
    values, counts = np.unique(data, return_counts=True)
    probabilities = counts / len(data)
    entropy = -np.sum(probabilities * np.log2(probabilities + 1e-10))
    return entropy

def plot_and_save(data, title, name, save_path):
    plt.style.use('seaborn-v0_8-darkgrid')
    plt.figure(figsize=(10, 6))
    
    entropy = calculate_entropy(data)
    color = '#1f77b4'
    edgecolor = '#0b3d5b'

    plt.hist(data, bins=range(257), color=color, edgecolor=edgecolor, alpha=0.8, density=True)
    plt.title(f'{title}\n(Entropy: {entropy:.5f} bit/B)', fontsize=13, fontweight='bold')
    plt.xlabel('Byte Value', fontsize=11)
    plt.ylabel('Probability', fontsize=11)
    plt.xlim(0, 255)
    
    if save_path:
        plt.savefig(save_path)
        print(f"Saved {name} histogram to {save_path}", file=sys.stderr)
    
    plt.tight_layout()

def main():
    parser = argparse.ArgumentParser(description='RNG Data Visualization')
    parser.add_argument('--stdin', action='store_true', help='Read data from stdin (CSV format: raw,processed)')
    parser.add_argument('--file1', type=str, help='Path to raw data file')
    parser.add_argument('--file2', type=str, help='Path to processed data file')
    parser.add_argument('--name1', type=str, default='Raw Data', help='Label for the first dataset')
    parser.add_argument('--name2', type=str, default='After Hyperchaos', help='Label for the second dataset')
    parser.add_argument('--save1', type=str, help='Path to save the first histogram image')
    parser.add_argument('--save2', type=str, help='Path to save the second histogram image')
    
    args = parser.parse_args()

    raw_data = []
    processed_data = []

    if args.stdin:
        print("Waiting for data from stdin (Ctrl+C to finish and plot)...", file=sys.stderr)
        try:
            reader = csv.reader(sys.stdin)
            first_line = next(reader, None)
            if first_line and first_line[0] == 'raw':
                pass
            elif first_line:
                raw_data.append(int(first_line[0]))
                processed_data.append(int(first_line[1]))

            for row in reader:
                if len(row) >= 2:
                    raw_data.append(int(row[0]))
                    processed_data.append(int(row[1]))
        except KeyboardInterrupt:
            pass
        except Exception as e:
            print(f"Error reading from stdin: {e}", file=sys.stderr)
    
    elif args.file1 and args.file2:
        try:
            with open(args.file1, 'r') as f1, open(args.file2, 'r') as f2:
                raw_data = [int(line.strip()) for line in f1 if line.strip()]
                processed_data = [int(line.strip()) for line in f2 if line.strip()]
        except Exception as e:
            print(f"Error reading files: {e}", file=sys.stderr)
            return
    else:
        print("You must provide either --stdin or both --file1 and --file2.", file=sys.stderr)
        return

    if not raw_data or not processed_data:
        print("No data to display.", file=sys.stderr)
        return

    print(f"Processed {len(raw_data)} samples.", file=sys.stderr)
    
    # Plot/Save first histogram
    plot_and_save(raw_data, args.name1, "first", args.save1)
    
    # Plot/Save second histogram
    plot_and_save(processed_data, args.name2, "second", args.save2)
    
    plt.show()

if __name__ == "__main__":
    main()
