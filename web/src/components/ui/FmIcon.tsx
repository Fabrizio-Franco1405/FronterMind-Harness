interface FmIconProps {
  /** Ruta relativa de Qlementine, ej: "action/plus" o "navigation/menu-burger" */
  name: string;
  size?: 12 | 16 | 24 | 32;
  className?: string;
}

export function FmIcon({ name, size = 16, className = "" }: FmIconProps) {
  const url = "/icons/" + size + "/" + name + ".svg";
  return (
    <span
      aria-hidden="true"
      className={"inline-block shrink-0 bg-current " + className}
      style={{
        width: size,
        height: size,
        WebkitMaskImage: "url(" + url + ")",
        maskImage: "url(" + url + ")",
        WebkitMaskRepeat: "no-repeat",
        maskRepeat: "no-repeat",
        WebkitMaskPosition: "center",
        maskPosition: "center",
        WebkitMaskSize: "contain",
        maskSize: "contain",
      }}
    />
  );
}
